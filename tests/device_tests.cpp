// Full-device integration, without changes to AVM or Ardens. Host allocations
// below belong to the QA tool; the guest remains fixed-capacity C++20.
#include "absim.hpp"
#include "avm_spi_observer.hpp"

#pragma pack(push, 1)
#include "rpg.h"
#include "cutscene_stage.h"
#include "overlay.h"
#include "pause_menu.h"
#include "soundscape.h"
#include "map_positions.h"
#include "world_assets.h"
#include "tile_ids.h"
#pragma pack(pop)
// BattleUnit uses byte-sized bit-field allocation units; packing it would change those offsets.
#include "battle.h"
#include "runtime_workspace.h"
#include "battle_fixtures.h"
#include "logic/area_runic_cave.h"
#include "logic/area_village.h"
#include "logic/south_road.h"
#include "logic/stone_guardian.h"
#include "logic/sunken_hall.h"
#include "music_catalog.h"

#include <filesystem>
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

namespace fs = std::filesystem;

// Functional diagnostics may continue past measured timing failures. The
// default device suite still enforces every existing frame budget.
// RPG_NO_TIMING_CHECK keeps a manual measurement going past a frame that exceeds its budget.
static bool check_timing = std::getenv("RPG_NO_TIMING_CHECK") == nullptr;

static_assert(sizeof(Game) == 23 + sizeof(Party) + sizeof(Supplies) + WorldFlags::BYTE_COUNT +
                                  sizeof(NpcPool) + sizeof(AudioOptions) + sizeof(QUEST_ID) +
                                  sizeof(uint16_t) + sizeof(TransientBits) + sizeof(ExploredChunks),
              "update QA reader if the guest state layout changes");

static void require(bool ok, char const* message) {
    if(!ok)
        throw std::runtime_error(message);
}

struct Cost {
    uint64_t total = 0, render = 0, begin = 0, end = 0;
    uint64_t reload = 0, chunks = 0, collision = 0;
};

// Optional emulator-only tracing; no guest instructions are added.
// Exact PC attribution uses single AVR stepping; marker-only tracing preserves ordinary stepping.
// The interpreter boundary is checked against interp-boundary.json by the driver.
// The guest's runtime workspace address, from the command line; see main.
static unsigned workspace_address_arg;

// The saved Game, and the exploration view that the runtime workspace holds beside it.
struct Snapshot : Game {
    ExplorationWorkspace view;
};

struct FrameTrace {
    static inline unsigned next_instance;
    unsigned instance = next_instance++, sequence = 0, active_pc = 0;
    fs::path directory;
    std::ofstream frames;
    std::vector<uint64_t> cycles;
    std::array<bool, 256> present{};
    unsigned activated = 0, retired = 0, offers = 0, site_checks = 0;
    std::vector<std::pair<unsigned, unsigned>> events;
    std::vector<unsigned> region_ids;
    std::array<uint64_t, 22> regions{};
    unsigned active_region = 0;
    uint64_t worst = 0;
    bool instruction_profile = std::getenv("RPG_FRAME_COARSE") == nullptr;
    Snapshot initial{};

    FrameTrace() {
        if(auto path = std::getenv("RPG_FRAME_TRACE")) {
            directory = path;
            fs::create_directories(directory);
            frames.open(directory / ("frames-" + std::to_string(instance) + ".jsonl"));
            ensure_pc(65535);
            if(auto file = std::getenv("RPG_FRAME_EVENTS")) {
                std::ifstream input(file);
                unsigned pc, sites, offer, region;
                while(input >> pc >> sites >> offer >> region)
                    if(region < regions.size()) {
                        ensure_pc(pc);
                        events[pc] = {sites, offer};
                        region_ids[pc] = region;
                    }
            }
        }
    }

    explicit operator bool() const {
        return frames.is_open();
    }

    void ensure_pc(unsigned pc) {
        require(pc < (1u << 24), "frame trace PC exceeds AVM code address range");
        if(pc < cycles.size())
            return;
        cycles.resize(pc + 1);
        events.resize(pc + 1);
        region_ids.resize(pc + 1);
    }

    void begin(Snapshot const& g) {
        initial = g;
        std::fill(cycles.begin(), cycles.end(), 0);
        regions.fill(0);
        present.fill(false);
        for(auto const& n : g.npcs.actors)
            if(n.id)
                present[(uint8_t)n.id] = true;
        activated = retired = offers = site_checks = 0;
    }

    void boundary(Snapshot const& g, unsigned pc) {
        active_pc = pc;
        ensure_pc(pc);
        if(pc < events.size()) {
            active_region = region_ids[pc];
            site_checks += events[pc].first;
            offers += events[pc].second;
        }
        std::array<bool, 256> now{};
        for(auto const& n : g.npcs.actors)
            if(n.id)
                now[(uint8_t)n.id] = true;
        for(unsigned id = 1; id < NPC_ID_LIMIT; ++id) {
            activated += now[id] && !present[id];
            retired += !now[id] && present[id];
        }
        present = now;
    }

    void finish(Snapshot const& g, unsigned serial, Cost const& cost, bool exploration) {
        frames << "{\"instance\":" << instance << ",\"sequence\":" << sequence
               << ",\"serial\":" << serial << ",\"cycles\":" << cost.total
               << ",\"instruction_profile\":" << instruction_profile
               << ",\"exploration\":" << exploration << ",\"render\":" << cost.render
               << ",\"reload\":" << cost.reload << ",\"chunks\":" << cost.chunks
               << ",\"actors_collision\":" << cost.collision << ",\"area\":" << unsigned(g.area)
               << ",\"player\":[" << g.player.x << ',' << g.player.y << "],\"camera\":["
               << g.view.camera.x << ',' << g.view.camera.y << "],\"cache\":[" << unsigned(g.view.cache.origin_tx)
               << ',' << unsigned(g.view.cache.origin_ty) << "],\"initial_camera\":[" << initial.view.camera.x
               << ',' << initial.view.camera.y << "],\"initial_cache\":["
               << unsigned(initial.view.cache.origin_tx) << ',' << unsigned(initial.view.cache.origin_ty)
               << "],\"activations\":" << (instruction_profile ? std::to_string(activated) : "null")
               << ",\"retirements\":" << (instruction_profile ? std::to_string(retired) : "null")
               << ",\"site_checks\":"
               << (instruction_profile ? std::to_string(site_checks) : "null")
               << ",\"candidate_offers\":"
               << (instruction_profile ? std::to_string(offers) : "null") << ",\"actors\":[";
        bool comma = false;
        for(auto const& n : g.npcs.actors) {
            if(!n.id)
                break;
            if(comma)
                frames << ',';
            comma = true;
            frames << '[' << unsigned(n.id) << ',' << n.actor.x << ',' << n.actor.y << ','
                   << unsigned(n.behavior) << ',' << unsigned(n.state) << ']';
        }
        frames << "],\"regions\":[";
        for(unsigned i = 0; i < regions.size(); ++i) {
            if(i)
                frames << ',';
            frames << regions[i];
        }
        frames << "]}\n";
        if(instruction_profile && exploration &&
           (cost.total > worst || cost.total >= 310000 || serial == 74 || serial == 180 ||
            std::getenv("RPG_FRAME_ALL"))) {
            std::ofstream out(directory / ("pcs-" + std::to_string(instance) + "-" +
                                           std::to_string(sequence) + ".csv"));
            out << "pc,cycles\n";
            for(unsigned pc = 0; pc < cycles.size(); ++pc)
                if(cycles[pc])
                    out << pc << ',' << cycles[pc] << '\n';
        }
        if(exploration)
            worst = std::max(worst, cost.total);
        ++sequence;
    }
};

// The one-shot effect stream's status byte in the interpreter's audio RAM, beside the music's:
// nonzero while an effect plays. The platform's sfx_ambient and chained effects read the same fact
// through avm_audio_status.
constexpr unsigned AUDIO_SFX_STATUS = 0xa58;

// The guest's frame mark, which every device in this process reads.
static unsigned frame_busy_arg = 0;

// Frames, each measured from the clock tick that starts it to its wait for the next.
struct FrameStats {
    unsigned frames = 0;
    unsigned over_budget = 0;
    uint64_t total = 0, worst = 0;
    unsigned worst_frame = 0; // Counted from the first that was measured.
};

struct Device {
    std::unique_ptr<absim::arduboy_t> ab = std::make_unique<absim::arduboy_t>();
    unsigned game_addr, marker_addr, serial_addr, dialog_addr, phase_addr = 0;
    unsigned battle_pointer_addr = 0, battle_ready_addr = 0, panel_addr = 0;
    // The runtime workspace, which holds the exploration view. Every device in this process reads it.
    unsigned workspace_addr = workspace_address_arg;
    uint8_t previous_phase = 0;
    uint64_t phase_begin = 0;
    Cost stages;
    FrameTrace trace;
    uint8_t buttons = 0, previous_marker = 0;
    bool started = false;
    bool proof = false;
    uint8_t frame_area = 0;
    // Set when dialog opened during the frame, which then waited on the player.
    bool frame_waited = false;
    // Set to leave the next frame out of the budget: it prepares a scene that a test injected.
    bool prepare_next = false;
    // Set whenever the effect stream is seen playing or the audio hardware is seen running, and
    // cleared by the test that listens.
    bool sfx_heard = false, audio_on = false;
    // The captions that play_scene has answered.
    unsigned captions = 0;
    uint64_t begin = 0, render_begin = 0;
    // The guest's mark from a frame's start to its wait, and the frames measured since the last
    // measure_frames(). The proof guest has no mark, only its frame markers.
    unsigned busy_addr = frame_busy_arg;
    uint8_t previous_busy = 0;
    uint64_t frame_start = 0;
    // Set when the frame in progress prepares a scene that a test injected.
    bool frame_prepares = false;
    // Set when the guest marks the frame in progress as a transition between major game states.
    bool frame_transition = false;
    FrameStats measured;
    Cost last;
    std::vector<Cost> frames;
    std::vector<Cost> transitions;
    void (*cycle_observer)(void*, bool) = nullptr;
    void* observer_context = nullptr;

    Device(fs::path const& package, unsigned g, unsigned m, unsigned s, unsigned q, bool p = false)
        : game_addr(g), marker_addr(m), serial_addr(s), dialog_addr(q), proof(p) {
        if(package.stem().extension() == ".fxc") {
            ab->program_state.cfg.fxport_reg = absim::reg::addr::PORTE;
            ab->program_state.cfg.fxport_mask = absim::reg::bit::PORTE::PORTE2;
        }

        std::ifstream f(package, std::ios::binary);
        auto error = ab->load_file(package.string().c_str(), f);
        if(!error.empty())
            throw std::runtime_error(error);

        ab->core_state.cpu.no_merged = true;
        ab->core_state.cpu.autobreaks.reset();
        avm_test::observe_spi_writes(ab->core_state.cpu);
        bootloader_usb_handoff();
    }

    void bootloader_usb_handoff() {
        // Cathy3K detaches USB before jumping to the sketch, but leaves its
        // USB interrupt enables set. A pending suspend is valid at handoff.
        auto& cpu = ab->core_state.cpu;
        cpu.st(absim::reg::addr::USBCON,
               absim::reg::bit::USBCON::USBE | absim::reg::bit::USBCON::OTGPADE);
        cpu.st(absim::reg::addr::UDCON, absim::reg::bit::UDCON::DETACH);
        cpu.st(absim::reg::addr::UDIEN,
               absim::reg::bit::UDIEN::EORSTE | absim::reg::bit::UDIEN::SUSPE);
        cpu.data[absim::reg::addr::UDINT] = absim::reg::bit::UDINT::SUSPI;
    }

    Snapshot state() const {
        require(workspace_addr || proof, "missing runtime workspace address");
        Snapshot g{};
        memcpy(&g, &ab->core_state.cpu.data[game_addr], sizeof(Game));
        if(workspace_addr)
            memcpy(&g.view, &ab->core_state.cpu.data[workspace_addr], sizeof(g.view));
        return g;
    }

    void set_state(Game const& g) {
        memcpy(&ab->core_state.cpu.data[game_addr], &g, sizeof(g));
    }

    unsigned battle_address() const {
        require(battle_pointer_addr, "missing battle QA pointer address");
        auto const& ram = ab->core_state.cpu.data;
        return ram[battle_pointer_addr] | (unsigned)ram[battle_pointer_addr + 1] << 8;
    }

    void set_battle(BattleState const& state) {
        unsigned addr = battle_address();
        require(addr != 0, "no active battle");
        memcpy(&ab->core_state.cpu.data[addr], &state, sizeof(state));
    }

    BattleState battle_state() const {
        unsigned addr = battle_address();
        require(addr != 0, "no active battle");
        BattleState state;
        memcpy(&state, &ab->core_state.cpu.data[addr], sizeof(state));
        return state;
    }

    uint8_t cached_tile(uint8_t x, uint8_t y) const {
        Snapshot g = state();
        int dx = int(x) - g.view.cache.origin_tx, dy = int(y) - g.view.cache.origin_ty;
        require(dx >= 0 && dx < CACHE_WIDTH && dy >= 0 && dy < CACHE_HEIGHT,
                "QA tile is outside the live cache");
        return g.view.cache.tiles[dy * CACHE_WIDTH + dx];
    }

    unsigned serial() const {
        auto const& d = ab->core_state.cpu.data;
        return d[serial_addr] | unsigned(d[serial_addr + 1]) << 8;
    }

    void pins() {
        auto& d = ab->core_state.cpu.data;
        d[absim::reg::addr::PINF] = uint8_t(0xf0 & ~buttons);
        d[absim::reg::addr::PINE] = (buttons & BTN_A) ? 0 : 0x40;
        d[absim::reg::addr::PINB] = (buttons & BTN_B) ? 0 : 0x10;
    }

    // Brings the lazily updated peripheral state, such as timer counts, up to the current cycle.
    // Ardens' own run loop does this on return. Doing it after every instruction costs 5x the
    // speed of the emulation, so only the calls that hand control back to a test do it.
    void sync() {
        ab->core_state.cpu.update_all();
    }

    // Runs one instruction. RAM and the registers the guest writes are current afterwards.
    void step() {
        if(cycle_observer)
            cycle_observer(observer_context, false);
        pins();
        // Display refreshes call advance(0), which resets no_merged. Exact PC
        // attribution needs single AVR instructions throughout diagnostic runs.
        if(trace && trace.instruction_profile)
            ab->core_state.cpu.no_merged = true;
        auto const& before_cpu = ab->core_state.cpu;
        uint64_t before_cycle = before_cpu.cycle_count;
        if(trace && trace.instruction_profile && previous_marker) {
            unsigned pc = before_cpu.pc;
            if(pc >= 256 && pc < 1280 && (pc - 256) % 4 == 0)
                trace.boundary(state(), before_cpu.data[4] | unsigned(before_cpu.data[5]) << 8 |
                                            unsigned(before_cpu.data[6]) << 16);
        }
        ab->cycle();
        if(cycle_observer)
            cycle_observer(observer_context, true);

        auto const& cpu = ab->core_state.cpu;
        require(!cpu.should_autobreak(), "native interpreter fault");
        if(cpu.data[AUDIO_SFX_STATUS])
            sfx_heard = true;
        if(cpu.data[absim::reg::addr::TCCR4B])
            audio_on = true;
        if(trace && trace.instruction_profile && previous_marker &&
           trace.active_pc < trace.cycles.size()) {
            uint64_t elapsed = cpu.cycle_count - before_cycle;
            trace.cycles[trace.active_pc] += elapsed;
            trace.regions[trace.active_region] += elapsed;
        }

        uint8_t marker = cpu.data[marker_addr];
        if(marker && prompt() != DIALOG_CLOSED)
            frame_waited = true;
        if(marker != previous_marker) {
            if(marker == 1) {
                frame_waited = prepare_next;
                prepare_next = false;
                begin = cpu.cycle_count;
                frame_area = proof ? 0 : state().area;
                stages = {};
                if(trace)
                    trace.begin(state());
                previous_phase = 0;
                phase_begin = begin;
                if(proof || state().party.count)
                    started = true;
            }
            if(marker == 2)
                render_begin = cpu.cycle_count;
            if(marker == 0 && previous_marker == 3 && begin) {
                last = {cpu.cycle_count - begin, cpu.cycle_count - render_begin, begin,
                        cpu.cycle_count};
                last.reload = stages.reload;
                last.chunks = stages.chunks;
                last.collision = stages.collision;
                // The trace marks the frames that teleported or waited on the player.
                bool const budgeted = !frame_waited && (proof || state().area == frame_area);
                if(trace)
                    trace.finish(state(), serial(), last, budgeted);
                frames.push_back(last);
            }
            previous_marker = marker;
        }
        if(busy_addr && cpu.data[busy_addr] != previous_busy) {
            uint8_t const busy = cpu.data[busy_addr];
            if(busy == 2) {
                frame_transition = true;
            } else if(busy && !previous_busy) {
                frame_start = cpu.cycle_count;
                frame_prepares = prepare_next;
                frame_transition = false;
            } else if(!busy && frame_start && !frame_prepares) {
                finish_frame(cpu.cycle_count - frame_start);
            }
            previous_busy = busy;
        }
        if(phase_addr && marker) {
            uint8_t phase = cpu.data[phase_addr];
            if(phase != previous_phase) {
                uint64_t elapsed = cpu.cycle_count - phase_begin;
                if(previous_phase == 4)
                    stages.reload += elapsed;
                if(previous_phase == 5)
                    stages.chunks += elapsed;
                if(previous_phase == 6)
                    stages.collision += elapsed;
                previous_phase = phase;
                phase_begin = cpu.cycle_count;
            }
        }
    }

    // Counts a frame's work and holds it to the budget.
    void finish_frame(uint64_t cost) {
        // A marked transition may take up to two frames' work. It is listed, not measured.
        if(frame_transition && cost > 320000 && cost <= 640000) {
            std::cout << "{\"transition_frame_cycles\":" << cost << "}" << std::endl;
            return;
        }
        ++measured.frames;
        measured.total += cost;
        if(cost > measured.worst) {
            measured.worst = cost;
            measured.worst_frame = measured.frames;
        }
        measured.over_budget += cost > 320000;
        if(check_timing && cost > 320000) {
            std::cerr << "Over-budget frame: " << cost << " cycles, serial=" << serial()
                      << " area=" << unsigned(state().area) << " player=" << state().player.x << ','
                      << state().player.y << '\n';
            require(false, "frame exceeded the 320000-cycle budget");
        }
    }

    void measure_frames() {
        measured = {};
    }

    void finish_current_frame() {
        for(uint64_t deadline = ab->core_state.cpu.cycle_count + 32000000; previous_busy;) {
            step();
            require(ab->core_state.cpu.cycle_count < deadline, "the last frame did not end");
        }
    }

    DIALOG_PROMPT prompt() const {
        return proof ? DIALOG_CLOSED : (DIALOG_PROMPT)ab->core_state.cpu.data[dialog_addr];
    }

    void advance(uint8_t held, uint64_t cycles = 800000) {
        buttons = held;
        uint64_t end = ab->core_state.cpu.cycle_count + cycles;
        while(ab->core_state.cpu.cycle_count < end)
            step();
        sync();
    }

    BATTLE_QA_PHASE battle_phase() const {
        return (BATTLE_QA_PHASE)ab->core_state.cpu.data[battle_ready_addr];
    }

    void wait_for_battle(unsigned previous_activations = 256, bool formation = false) {
        require(battle_ready_addr, "missing battle QA readiness address");
        buttons = 0;
        uint64_t deadline = ab->core_state.cpu.cycle_count + 120000000;
        for(;;) {
            auto phase = battle_phase();
            if((formation ? phase == BATTLE_QA_FORMATION
                          : phase == BATTLE_QA_INPUT || phase == BATTLE_QA_RESULT) &&
               (previous_activations == 256 || battle_state().activations != previous_activations))
                return sync();
            if(ab->core_state.cpu.cycle_count >= deadline) {
                auto state = battle_state();
                std::cerr << "battle wait: phase=" << unsigned(phase)
                          << " previous=" << previous_activations
                          << " activations=" << unsigned(state.activations)
                          << " turn=" << unsigned(state.turn) << " ended=" << state.ended
                          << " prompt=" << unsigned(prompt()) << '\n';
                require(false, "battle readiness timeout");
            }
            step();
        }
    }

    bool music_enabled() const {
        return ab->core_state.cpu.data[absim::reg::addr::TCCR4B] != 0;
    }

    void verify_music() {
        require(music_enabled(), "music sample timer is disabled");
        uint8_t low = 255, high = 0;
        buttons = 0;
        // Cover more than a full beat, including gaps between percussion hits.
        uint64_t end = ab->core_state.cpu.cycle_count + 10000000;
        while(ab->core_state.cpu.cycle_count < end) {
            step();
            auto sample = ab->core_state.cpu.data[absim::reg::addr::OCR4A];
            low = std::min(low, sample);
            high = std::max(high, sample);
        }
        require(low < 128 && high > 128, "music produced no audible PWM waveform");
    }

    void frame(uint8_t held = 0) {
        if(prompt() != DIALOG_CLOSED) {
            advance(held);
            return;
        }
        buttons = held;
        uint64_t deadline = ab->core_state.cpu.cycle_count + 32000000;
        while(!started) {
            step();
            require(ab->core_state.cpu.cycle_count < deadline, "boot timeout");
        }

        // The guest writes the serial one byte at a time. At a carry, observing each
        // byte separately can count the same frame twice; the completed marker cannot.
        auto old_frames = frames.size();
        uint8_t previous_area = proof ? 0 : state().area;
        do {
            step();
            require(ab->core_state.cpu.cycle_count < deadline, "frame timeout");
            if(prompt() != DIALOG_CLOSED)
                return sync();
        } while(frames.size() == old_frames);
        // Marker zero precedes the serial increment. Return only after its full
        // value is visible, so callers also observe the completed frame's serial.
        unsigned completed_serial = (serial() + 1) & 0xFFFF;
        while(serial() != completed_serial) {
            step();
            require(ab->core_state.cpu.cycle_count < deadline, "frame serial timeout");
        }
        if(!proof && previous_area != state().area)
            transitions.push_back(last);
        sync();
    }

    void hold(uint8_t held, unsigned n) {
        while(n--)
            frame(held);
        frame();
    }

    void tap(uint8_t held) {
        advance(0);
        advance(held);
        advance(0, 1600000);
    }

    void accept_formation() {
        wait_for_battle(256, true);
        tap(BTN_B);
        tap(BTN_A);
        wait_for_battle();
    }

    void open_title() {
        advance(0, 3200000);
        tap(BTN_A);
        advance(0, 8000000);
    }

    // Lets letters finish typing until the overlay reaches a prompt.
    void wait_for_typing() {
        uint64_t deadline = ab->core_state.cpu.cycle_count + 200000000;
        while(prompt() == DIALOG_TYPING) {
            advance(0, 533334);
            require(ab->core_state.cpu.cycle_count < deadline, "dialog typing timeout");
        }
        require(prompt() != DIALOG_CLOSED, "dialog closed while typing");
    }

    // Waits for typing, then half a second so the advance guard has passed.
    void wait_for_prompt() {
        wait_for_typing();
        advance(0, 8000000);
    }

    void dismiss_dialog(bool resume_exploration = true) {
        for(unsigned page = 0; page < 16; ++page) {
            wait_for_prompt();
            auto current = prompt();
            require(current == DIALOG_MORE || current == DIALOG_DONE,
                    "expected a text dialog prompt");
            tap(BTN_A);
            if(current == DIALOG_DONE) {
                require(prompt() == DIALOG_CLOSED, "dialog did not close");
                // Closing animation finishes before the next exploration update.
                if(resume_exploration)
                    frame();
                return;
            }
        }
        throw std::runtime_error("dialog exceeded the page bound");
    }

    void capture(fs::path const& path, bool wait_for_scanout = false) {
        // A new scene or dialog panel may still be scanning out.
        if(wait_for_scanout || prompt() != DIALOG_CLOSED)
            advance(0, 1600000);

        // cycle() advances the OLED; advance(0) refreshes its unfiltered visible array.
        ab->advance(0);
        auto const& pixels = ab->peripherals.display.filtered_pixels;
        if(!std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; })) {
            auto const& disp = ab->peripherals.display;
            std::cerr << "display on=" << disp.display_on << " pump=" << disp.enable_charge_pump
                      << " filter=" << disp.enable_filter << " row=" << unsigned(disp.row)
                      << " clock=" << disp.ps_per_clk
                      << " cycles=" << ab->core_state.cpu.cycle_count
                      << " avr_pc=" << ab->core_state.cpu.pc * 2
                      << " UDIEN=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::UDIEN])
                      << " UDINT=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::UDINT])
                      << " PORTB=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::PORTB])
                      << " DDRB=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::DDRB])
                      << " SPCR=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::SPCR])
                      << " SPSR=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::SPSR])
                      << " PLLCSR=" << unsigned(ab->core_state.cpu.data[absim::reg::addr::PLLCSR])
                      << " ram_nonzero="
                      << std::count_if(disp.ram.begin(), disp.ram.end(),
                                       [](auto p) { return p != 0; })
                      << '\n';
            throw std::runtime_error("blank visible display");
        }

        std::ofstream out(path, std::ios::binary);
        out << "P5\n128 64\n255\n";
        out.write(reinterpret_cast<char const*>(pixels.data()), pixels.size());
    }

    std::vector<uint8_t> sector() const {
        absim::w25q128_t::fx_data_save_layout_t layout{};
        require(absim::w25q128_t::make_data_save_layout(ab->program_state.fxdata.size(),
                                                        ab->program_state.fxsave.size(), layout),
                "FX layout");

        std::vector<uint8_t> bytes(4096);
        for(unsigned i = 0; i < 4096; ++i)
            bytes[i] = ab->peripherals.fx.read_byte(layout.save_offset + i);
        return bytes;
    }

    void import_sector(std::vector<uint8_t> const& bytes) {
        ab->program_state.fxsave = bytes;
        ab->reload_fx();
        ab->reset();
        ab->core_state.cpu.no_merged = true;
        ab->core_state.cpu.autobreaks.reset();
        avm_test::observe_spi_writes(ab->core_state.cpu);
        bootloader_usb_handoff();
    }
};

// The frames since the last measure_frames().
static void report_frames(char const* name, Device const& d, std::string const& extra = {}) {
    FrameStats const& measured = d.measured;
    require(measured.frames != 0, "no frames to measure");
    std::cout << "{\"workload\":\"" << name << "\",\"frames\":" << measured.frames
              << ",\"average_cycles\":" << measured.total / measured.frames
              << ",\"worst_cycles\":" << measured.worst
              << ",\"worst_frame\":" << measured.worst_frame
              << ",\"over_budget\":" << measured.over_budget << extra
              << ",\"budget_cycles\":320000}" << std::endl;
}

// Reads the dialog that is open to its end, answering every page with A, and returns how many
// pages it read. Lines that follow one another keep the panel open, and are all read.
static unsigned read_dialog(Device& d) {
    unsigned pages = 0;
    do {
        d.wait_for_prompt();
        require(d.prompt() == DIALOG_MORE || d.prompt() == DIALOG_DONE,
                "expected a text dialog prompt");
        d.tap(BTN_A);
        d.advance(0, 1600000);
        require(++pages <= 16, "dialog exceeded the page bound");
    } while(d.prompt() != DIALOG_CLOSED);
    return pages;
}

// The cutscene stage in the runtime workspace, which holds it while a cutscene plays.
static CutsceneStage cutscene_stage(Device const& d) {
    require(d.workspace_addr, "missing runtime workspace address");
    CutsceneStage stage;
    memcpy(&stage, &d.ab->core_state.cpu.data[d.workspace_addr], sizeof(stage));
    return stage;
}

// Whether a flashback's caption waits for the player: the button blinks over a stage with nothing
// on it, which no scene ever shows.
static bool caption_waits(Device const& d) {
    CutsceneStage const stage = cutscene_stage(d);
    if(!stage.prompt || stage.prompt > 2 * PROMPT_BLINK_FRAMES || stage.camera.x ||
       stage.camera.y || stage.window_x != UINT8_MAX || stage.window_y != UINT8_MAX)
        return false;
    return std::none_of(std::begin(stage.actors), std::end(stage.actors),
                        [](CutsceneActor const& actor) { return actor.flags; });
}

// The caption's words stand in the middle of the screen, above the buttons.
static void verify_caption_centered(Device& d) {
    d.ab->advance(0);
    auto const& pixels = d.ab->peripherals.display.filtered_pixels;
    unsigned left = 128, right = 0, top = 64, bottom = 0;
    for(unsigned y = 0; y < 54; ++y)
        for(unsigned x = 0; x < 128; ++x)
            if(pixels[y * 128 + x]) {
                left = std::min(left, x);
                right = std::max(right, x);
                top = std::min(top, y);
                bottom = std::max(bottom, y);
            }
    require(left < right && left + right >= 125 && left + right <= 129 && top + bottom >= 59 &&
                top + bottom <= 67,
            "a caption is not in the middle of the screen");
}

// The opening's last scene goes on while the A button waits: the magic plays, creatures of many
// kinds arrive and walk off, and the button blinks.
static void linger_in_opening(Device& d, uint64_t cycles, fs::path const& captures) {
    std::array<bool, 256> kinds{};
    bool filled = false, outlined = false;
    unsigned most = 0, polls = 0;
    uint64_t const end = d.ab->core_state.cpu.cycle_count + cycles;
    while(d.ab->core_state.cpu.cycle_count < end) {
        d.advance(0, 1600000);
        // Every poll is a tenth of a second.
        if(!captures.empty() && ++polls % 7 == 0)
            d.capture(captures / ("summon-" + std::to_string(1000 + polls) + ".pgm"));
        CutsceneStage stage = cutscene_stage(d);
        require(d.state().area == AREA_RITUAL && d.prompt() == DIALOG_CLOSED && stage.prompt,
                "the opening cutscene ended without a press");
        // The button wears its outline for the second half of each blink.
        (stage.prompt > PROMPT_BLINK_FRAMES ? outlined : filled) = true;
        unsigned present = 0;
        for(auto const& actor : stage.actors)
            if(actor.flags) {
                kinds[actor.row] = true;
                ++present;
            }
        most = std::max(most, present);
    }
    require(filled && outlined, "the A button does not blink");
    require(std::count(kinds.begin() + 16, kinds.begin() + 31, true) >= 12,
            "the summoning did not go on with many kinds of creature");
    require(most > 2 && most < CUTSCENE_ACTORS, "the summoned crowd is out of bounds");
}

// Watches the opening cutscene of a new game, answering each of its lines and then its A button,
// until the traveler's waking line opens over the first exploration frame. With a directory, it
// keeps captures of the scene about once a second, and of each line. It waits `linger` cycles
// before it answers the button.
static void watch_opening(Device& d, fs::path const& captures = {}, uint64_t linger = 0) {
    constexpr uint64_t SECOND = 16000000;
    unsigned const serial = d.serial();
    d.measure_frames();
    uint64_t const start = d.ab->core_state.cpu.cycle_count;
    uint64_t next_capture = start;
    unsigned lines = 0, shots = 0;

    auto capture = [&](std::string const& name) {
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        // A fade passes through black, which is not worth keeping.
        if(std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; }))
            d.capture(captures / (name + ".pgm"));
    };
    if(!captures.empty())
        fs::create_directories(captures);

    bool pressed_early = false, answered = false;
    for(;;) {
        while(d.prompt() == DIALOG_CLOSED) {
            d.advance(0, 1600000);
            require(d.ab->core_state.cpu.cycle_count < start + 120 * SECOND + linger,
                    "the opening cutscene did not end");
            if(!captures.empty() && !answered &&
               d.ab->core_state.cpu.cycle_count >= next_capture) {
                next_capture += SECOND;
                capture("scene-" + std::to_string(100 + shots++));
            }
            if(answered && !captures.empty() && d.state().area == AREA_OUTDOOR &&
               cutscene_stage(d).actors[0].y < positions::BoulderA.y * TILE)
                capture("gate");
            if(lines < 5 || answered || d.state().area != AREA_RITUAL)
                continue;
            if(!cutscene_stage(d).prompt) {
                // A press before the button shows is not remembered.
                if(!pressed_early) {
                    d.advance(0, SECOND);
                    d.tap(BTN_A);
                    pressed_early = true;
                }
                continue;
            }
            require(pressed_early, "the A button showed at once");
            d.tap(BTN_B); // Show the skip prompt over the fully active summoning scene.
            if(!captures.empty())
                capture("button");
            if(linger)
                linger_in_opening(d, linger, captures);
            d.tap(BTN_A);
            require(cutscene_stage(d).continued, "A did not answer the cutscene's button");
            answered = true;
        }
        // The waking line opens once the player's own world is back.
        if(d.state().area != AREA_RITUAL)
            break;
        require(d.serial() == serial, "exploration advanced during the opening cutscene");
        require(d.music_enabled(), "the opening cutscene has no music");
        d.wait_for_typing();
        // The closed portrait must reach the OLED while the advance indicator is still delayed.
        auto const& display = d.ab->peripherals.display;
        unsigned const width = FACE_SPRITES[0], pages = FACE_SPRITES[1] / 8;
        auto const* closed_face = FACE_SPRITES + 2 + NPC_HOODED_FIGURE * 2 * width * pages;
        for(unsigned page = 0; page < pages; ++page) {
            for(unsigned x = 0; x < width; ++x) {
                unsigned const column = display.segment_remap ? 127 - x : x;
                require(display.ram[page * 128 + column] == closed_face[page * width + x],
                        "the speaker's mouth did not close before the advance indicator");
            }
        }
        d.advance(0, 8000000);
        if(!captures.empty())
            capture("line-" + std::to_string(lines + 1));
        ++lines;
        if(lines == 5) {
            auto const stage = cutscene_stage(d);
            require(stage.actors[1].flags && stage.actors[1].row == 16,
                    "Malrec did not get a rat when he asked for a dragon");
        }
        read_dialog(d);
    }

    require(lines == 5 && answered, "the opening did not hold its five dialog beats and button");
    require(d.measured.frames > 25 * 50, "the opening cutscene was over too quickly");
    Game after = d.state();
    require(after.area == AREA_OUTDOOR && after.player.x == positions::PlayerStart.x * TILE &&
                after.player.y == positions::PlayerStart.y * TILE,
            "the opening cutscene moved the traveler");
    require(after.flags.get_flag(FLAG_INTRO_SHOWN), "exploration did not open with the story");
    uint64_t const seconds = (d.ab->core_state.cpu.cycle_count - start) / SECOND;
    report_frames("opening_cutscene", d, ",\"seconds\":" + std::to_string(seconds));
}

// Starts a game from the title or a confirmed menu. Mark the opening as seen when the new game
// clears its state, before the guest asks whether the cutscene is due. The boot scenario watches it.
static void start_new_game(Device& d) {
    auto& ram = d.ab->core_state.cpu.data;
    uint8_t const& version = ram[d.game_addr + offsetof(Game, save_version)];
    uint64_t const deadline = d.ab->core_state.cpu.cycle_count + 32000000;
    d.buttons = BTN_A;
    // The new game clears the state, the version first, and then writes the version again.
    for(bool cleared = false; !(cleared && version == SAVE_VERSION); d.step()) {
        cleared = cleared || !version;
        require(d.ab->core_state.cpu.cycle_count < deadline, "the game did not restart");
    }
    ram[d.game_addr + offsetof(Game, flags) + FLAG_INTRO_SHOWN / 8] |=
        (uint8_t)(1 << (FLAG_INTRO_SHOWN % 8));
    d.buttons = 0;
    d.frame();
    require(d.state().area == AREA_OUTDOOR, "the new game did not reach exploration");
}

static void verify_new_game_from_menu(Device& d, std::vector<uint8_t> const& save) {
    d.tap(BTN_A);
    d.advance(0, 4800000);
    start_new_game(d);
    Game fresh = d.state();
    require(!d.battle_address() && fresh.player.x == positions::PlayerStart.x * TILE &&
                fresh.player.y == positions::PlayerStart.y * TILE && fresh.gold == 0 &&
                fresh.party.count == 1 && fresh.party.members[0].hp == PARTY_BASE_HP &&
                !fresh.get_flag(FLAG_RAT_DEFEATED),
            "New Game did not start with a fresh party and world");
    require(d.sector() == save, "New Game changed the stored save");
}

// Records the whole story, with every menu unlocked, so that a scenario tests its menus and
// mechanics without the story interrupting it. The facts stay ones that a save accepts: the Party
// menu follows the choice of classes, and the Supplies menu the report of the rat's defeat.
static void skip_story(Device& d) {
    d.frame();
    Game g = d.state();
    for(FLAG flag : {FLAG_INTRO_SHOWN, FLAG_HOME_STARTED, FLAG_BOULDERS_NOTICED, FLAG_LEFT_CLEARING,
                     FLAG_HOME_REACHED, FLAG_ELIZA_GREETED, FLAG_RAT_ACCEPTED, FLAG_RAT_SIGHTED,
                     FLAG_CLASSES_CHOSEN, FLAG_RAT_DEFEATED, FLAG_RAT_REPORTED, FLAG_MENU_JOURNAL,
                     FLAG_MENU_PARTY, FLAG_MENU_SUPPLIES})
        g.flags.set_flag(flag);
    d.set_state(g);
    d.frame();
}

// Moves the player between two frames, as a scene change would find them. NPCs around the new view
// may be cast although they are in sight.
static void place_player(Device& d, uint16_t x, uint16_t y, DIRECTION facing) {
    d.frame();
    Game g = d.state();
    g.player = {x, y, facing, 0};
    g.npcs.entering = 1;
    d.set_state(g);
    d.prepare_next = true;
    d.frame();
}

static void place_player(Device& d, TilePos cell, DIRECTION facing) {
    place_player(d, (uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE), facing);
}

// Stands the player under a door and walks in with A.
static void enter_house(Device& d, TilePos door, uint8_t interior = AREA_VILLAGE_INTERIORS) {
    place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, NORTH);
    d.advance(0, 1600000);
    require(d.state().can_interact, "house door did not become interactive");
    d.tap(BTN_A);
    d.advance(0, 4800000);
    require(d.state().area == interior, "the door did not enter the house");
}

// Walks out of a house from the floor above its exit.
static void leave_house(Device& d, TilePos exit) {
    place_player(d, {exit.area, exit.x, (uint8_t)(exit.y - 1)}, SOUTH);
    for(unsigned frames = 0; d.state().area == exit.area; ++frames) {
        require(frames < 2 * TILE, "walking onto the house exit did not leave");
        d.frame(BTN_DOWN);
    }
    d.advance(0, 4800000);
}

// Climbs out of a cave whose exit is in the wall above its first floor.
static void leave_cave(Device& d, TilePos exit) {
    place_player(d, {exit.area, exit.x, (uint8_t)(exit.y + 1)}, NORTH);
    for(unsigned frames = 0; d.state().area == exit.area; ++frames) {
        require(frames < 2 * TILE, "walking onto the cave's exit did not leave");
        d.frame(BTN_UP);
    }
    d.advance(0, 4800000);
}

static Npc find_actor(Device const& d, NPC_ID id) {
    Game g = d.state();
    for(auto const& actor : g.npcs.actors)
        if(actor.id == id)
            return actor;
    return Npc{};
}

// Stands the player just west of a character, which holds still, so that A reaches it.
static void face_npc(Device& d, NPC_ID id) {
    d.frame();
    Game g = d.state();
    for(auto& actor : g.npcs.actors)
        if(actor.id == id) {
            actor.state = NPC_STATE_NONE;
            actor.behavior = NPC_STAND;
            actor.timer = 200;
            g.player = {(uint16_t)(actor.actor.x - 12), actor.actor.y, EAST, 0};
            d.set_state(g);
            d.frame();
            return;
        }
    require(false, "the character to talk to is not present");
}

static void verify_actor_layers(Device& d, fs::path const& out) {
    Game original = d.state();
    Game fixture = original;
    // The fixture stands half a tile left of the spawn and one tile below it.
    uint16_t const spawn_x = positions::PlayerStart.x * TILE,
                   spawn_y = positions::PlayerStart.y * TILE;
    fixture.player = {(uint16_t)(spawn_x - 8), (uint16_t)(spawn_y + 8), SOUTH, 0};
    fixture.npcs = {};
    // Deliberately reverse the NPC slots relative to depth, with the player between.
    fixture.flags.set_flag(FLAG_RAT_REPORTED); // Eliza belongs in the village.
    fixture.npcs.actors[0].id = NPC_ELIZA;
    fixture.npcs.actors[0].assigned_site = positions::ElizaGarden;
    fixture.npcs.actors[0].actor = {(uint16_t)(spawn_x + 4), (uint16_t)(spawn_y + 12), SOUTH, 0};
    fixture.npcs.actors[1].id = NPC_BRAM;
    fixture.npcs.actors[1].assigned_site = positions::BramPost;
    fixture.npcs.actors[1].actor = {spawn_x, spawn_y, SOUTH, 0};
    d.set_state(fixture);
    d.frame();
    d.frame();
    Snapshot rendered = d.state();
    require(rendered.player.y == spawn_y + 8 && rendered.npcs.actors[0].actor.y == spawn_y + 12 &&
                rendered.npcs.actors[1].actor.y == spawn_y,
            "depth fixture unexpectedly moved");

    std::array<uint8_t, 1024> expected{}, covered{}, old_order{};
    auto compose = [&](std::array<uint8_t, 1024>& pixels, Actor const& actor, uint8_t row) {
        uint16_t frame = (uint16_t)row * 12 + SOUTH * 3;
        uint8_t const* bytes = ACTOR_SPRITES + 2 + frame * 64;
        int left = int(actor.x) - rendered.view.camera.x, top = int(actor.y) - rendered.view.camera.y;
        for(int y = 0; y < 16; ++y) {
            for(int x = 0; x < 16; ++x) {
                int sx = left + x, sy = top + y;
                if(sx < 0 || sx >= 128 || sy < 0 || sy >= 64)
                    continue;
                unsigned source = ((y / 8) * 16 + x) * 2;
                if(!(bytes[source + 1] & (1u << (y % 8))))
                    continue;
                unsigned dest = (sy / 8) * 128 + sx;
                uint8_t bit = (uint8_t)(1u << (sy % 8));
                covered[dest] |= bit;
                if(bytes[source] & (1u << (y % 8)))
                    pixels[dest] |= bit;
                else
                    pixels[dest] &= (uint8_t)~bit;
            }
        }
    };
    compose(expected, rendered.npcs.actors[1].actor, NpcContent<NPC_BRAM>::definition.sprite_row);
    compose(expected, rendered.player, 0);
    compose(expected, rendered.npcs.actors[0].actor, NpcContent<NPC_ELIZA>::definition.sprite_row);
    compose(old_order, rendered.npcs.actors[0].actor, NpcContent<NPC_ELIZA>::definition.sprite_row);
    compose(old_order, rendered.npcs.actors[1].actor, NpcContent<NPC_BRAM>::definition.sprite_row);
    compose(old_order, rendered.player, 0);
    require(expected != old_order, "depth fixture does not distinguish the previous draw order");
    d.capture(out / "actor-depth.pgm");
    auto const& actual = d.ab->peripherals.display.ram;
    for(unsigned i = 0; i < expected.size(); ++i) {
        // OLED segment remapping reverses physical RAM columns on the Arduboy.
        unsigned column = d.ab->peripherals.display.segment_remap ? 127 - i % 128 : i % 128;
        unsigned physical = (i / 128) * 128 + column;
        if((actual[physical] & covered[i]) != expected[i])
            std::cerr << "Depth pixel byte=" << i << " actual=" << unsigned(actual[physical])
                      << " expected=" << unsigned(expected[i]) << " mask=" << unsigned(covered[i])
                      << " camera=" << rendered.view.camera.x << ',' << rendered.view.camera.y << '\n';
        require((actual[physical] & covered[i]) == expected[i],
                "masked actor occlusion has the wrong depth order");
    }
    d.set_state(original);
    d.frame();
}

static void summary(char const* name, Device& d, unsigned n, uint8_t held = 0) {
    std::vector<Cost> costs;
    uint64_t sum = 0, worst = 0, render = 0, first = 0, last = 0;
    uint64_t reload = 0, chunks = 0, collision = 0;
    uint64_t reload_worst = 0, chunks_worst = 0, collision_worst = 0;

    d.measure_frames();
    for(unsigned i = 0; i < n; ++i) {
        d.frame(held);
        auto c = d.last;
        sum += c.total;
        render += c.render;
        reload += c.reload;
        chunks += c.chunks;
        collision += c.collision;
        reload_worst = std::max(reload_worst, c.reload);
        chunks_worst = std::max(chunks_worst, c.chunks);
        collision_worst = std::max(collision_worst, c.collision);
        worst = std::max(worst, c.total);
        if(!i)
            first = c.begin;
        last = c.begin;
        costs.push_back(c);
    }

    // The last frame ends at its wait.
    d.finish_current_frame();
    uint64_t average = sum / n;
    if(d.busy_addr) {
        average = d.measured.total / d.measured.frames;
        worst = d.measured.worst;
    }
    double fps = n > 1 ? double(n - 1) * 16000000.0 / double(last - first) : 0;
    require(!check_timing || worst <= 320000, "frame exceeded the 320000-cycle budget");
    std::cout << "{\"workload\":\"" << name << "\",\"frames\":" << n
              << ",\"average_cycles\":" << average << ",\"worst_cycles\":" << worst
              << ",\"average_render_display_cycles\":" << render / n << ",\"observed_fps\":" << fps
              << ",\"average_reload_cycles\":" << reload / n
              << ",\"worst_reload_cycles\":" << reload_worst
              << ",\"average_chunk_cycles\":" << chunks / n
              << ",\"worst_chunk_cycles\":" << chunks_worst
              << ",\"average_collision_cycles\":" << collision / n
              << ",\"worst_collision_cycles\":" << collision_worst
              << ",\"over_budget\":" << d.measured.over_budget
              << ",\"budget_cycles\":320000}\n";
}

struct GroveCell {
    uint8_t x, y;
};

// Host-only SPI observation of the frames actually sent to the OLED. It adds no guest markers or
// buffers. The framebuffer's absolute address is part of the AVM memory map.
struct FadeTrace {
    struct Frame {
        std::array<uint8_t, 1024> pixels;
        uint64_t cycle;
    };

    Device& device;
    std::vector<Frame> frames;
    Frame pending{};
    unsigned bytes = 0;
    uint64_t previous_transfer = 0;
    bool synchronized;

    explicit FadeTrace(Device& d)
        : device(d),
          synchronized((d.ab->core_state.cpu.data[absim::reg::addr::PORTD] & 0x40) != 0) {
        require(!d.cycle_observer, "another device observer is attached");
        std::copy_n(d.ab->core_state.cpu.data.begin() + 0x500, 1024, pending.pixels.begin());
        pending.cycle = d.ab->core_state.cpu.cycle_count;
        frames.push_back(pending);
        d.observer_context = this;
        d.cycle_observer = [](void* context, bool after) {
            static_cast<FadeTrace*>(context)->observe(after);
        };
    }

    ~FadeTrace() {
        device.cycle_observer = nullptr;
        device.observer_context = nullptr;
    }

    void observe(bool after) {
        auto const& cpu = device.ab->core_state.cpu;
        if(!after) {
            previous_transfer = cpu.spi_transmit_zero_cycle;
            return;
        }
        uint8_t port = cpu.data[absim::reg::addr::PORTD];
        // An observer may attach in the middle of a display transfer. Start at a complete
        // chip-select transaction so captured frames cannot wrap around the framebuffer.
        if(port & 0x40) {
            synchronized = true;
            bytes = 0;
        }
        if(!synchronized)
            return;
        if(!cpu.spi_busy || cpu.spi_transmit_zero_cycle == previous_transfer ||
           (port & 0x50) != 0x10)
            return;
        if(!bytes)
            pending.cycle = cpu.cycle_count;
        pending.pixels[bytes++] = cpu.spi_data_byte;
        if(bytes == pending.pixels.size()) {
            frames.push_back(pending);
            bytes = 0;
        }
    }

    void verify(char const* name) const {
        auto black = std::find_if(frames.begin() + 1, frames.end(), [](Frame const& f) {
            return std::all_of(f.pixels.begin(), f.pixels.end(), [](uint8_t p) { return p == 0; });
        });
        require(black != frames.end() && black - frames.begin() >= 8 && frames.end() - black > 8,
                "battle transition did not fade through black");
        auto first = black - 8;
        auto last = black + 8;
        require(first->pixels != black->pixels && last->pixels != black->pixels,
                "battle transition has an empty endpoint");
        constexpr uint8_t BAYER[4][4] = {
            {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
        for(auto frame = first + 1; frame <= last; ++frame) {
            unsigned step = frame <= black ? unsigned(frame - first) : unsigned(last - frame);
            auto const& source = frame <= black ? first->pixels : last->pixels;
            for(unsigned i = 0; i < source.size(); ++i) {
                uint8_t expected = source[i];
                for(unsigned bit = 0; bit < 8; ++bit) {
                    if(BAYER[bit % 4][i % 4] < step * 2)
                        expected &= uint8_t(~(1 << bit));
                }
                require(frame->pixels[i] == expected,
                        "battle dither changed or leaked scene pixels");
            }
        }
        report_frames(name, device);
    }
};

// An interaction, such as opening the pause menu, finishes within a second; its frames are
// measured as it runs.
struct Interaction {
    Device& device;
    uint64_t begin;

    explicit Interaction(Device& d) : device(d), begin(d.ab->core_state.cpu.cycle_count) {
        d.measure_frames();
    }

    void verify(char const* name) const {
        uint64_t elapsed = device.ab->core_state.cpu.cycle_count - begin;
        require(elapsed < 16000000, "pause interaction exceeded one second");
        report_frames(name, device, ",\"interaction_cycles\":" + std::to_string(elapsed));
    }
};

static FadeTrace::Frame pause_frame(Device& d) {
    FadeTrace trace(d);
    d.advance(0, 800000);
    return trace.frames.back();
}

static bool pause_row_visible(Device& d, unsigned row) {
    require(row < PAUSE_ROWS, "pause test row outside the viewport");
    auto pixels = pause_frame(d).pixels;
    unsigned baseline = PAUSE_FIRST_BASELINE + PAUSE_ROW_STEP * row;
    for(unsigned y = baseline - 5; y <= baseline; ++y)
        for(unsigned x = 4; x < 35; ++x)
            if(pixels[(y / 8) * 128 + x] & (1 << (y % 8)))
                return true;
    return false;
}

static bool confirmation_visible(Device& d) {
    auto pixels = pause_frame(d).pixels;
    auto pixel = [&](int x, int y) { return (pixels[y / 8 * 128 + x] >> (y % 8)) & 1; };
    int left = 64, right = 64;
    if(!pixel(64, 19))
        return false;
    while(left > 1 && pixel(left - 1, 19))
        --left;
    while(right < 126 && pixel(right + 1, 19))
        ++right;
    if(right - left < 60 || left + right < 126 || left + right > 127)
        return false;
    for(int x = left; x <= right; ++x)
        if(pixel(x, 18) || !pixel(x, 44) || pixel(x, 45))
            return false;
    for(int y = 19; y <= 44; ++y)
        if(pixel(left - 1, y) || !pixel(left, y) || !pixel(right, y) || pixel(right + 1, y))
            return false;
    return true;
}

static void open_audio(Device& d, bool can_load = false) {
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    if(can_load)
        d.tap(BTN_UP);
    d.tap(BTN_A);
    d.advance(0, 9600000);
}

static void verify_options_handoff(FadeTrace const& trace) {
    auto pixel = [](FadeTrace::Frame const& frame, int x, int y) {
        return (frame.pixels[y / 8 * 128 + x] >> (y % 8)) & 1;
    };
    auto left_edge = [&](FadeTrace::Frame const& frame, int visible) {
        for(int x = 0; x < visible; ++x)
            if(pixel(frame, x, 0) || pixel(frame, x, 1) != (x < visible - 1))
                return false;
        return true;
    };
    auto const& source = trace.frames[1];
    int width = 2;
    while(width < 128 && pixel(source, width - 1, 1))
        ++width;
    require(width > 2 && width < 128 && !pixel(source, 0, 1), "pause panel is missing");
    size_t at = 1;
    while(at < trace.frames.size() && !left_edge(trace.frames[at], (width + 1) / 2))
        ++at;
    int position = width * 16;
    do {
        position -= position / 2;
        int visible = (position + 8) / 16;
        require(at < trace.frames.size() && left_edge(trace.frames[at], visible),
                "pause did not ease out before Audio");
        auto const& frame = trace.frames[at++];
        for(unsigned i = 0; i < source.pixels.size(); ++i)
            if(i % 128 >= (unsigned)width)
                require(frame.pixels[i] == source.pixels[i],
                        "world brightened during Audio handoff");
    } while((position + 8) / 16);

    auto const& faded_world = trace.frames[at - 1];
    constexpr int OUTSIDE_AUDIO = 128 - AUDIO_WIDTH - 1;
    position = 0;
    do {
        int distance = AUDIO_WIDTH * 16 - position;
        position = distance <= 1 ? AUDIO_WIDTH * 16 : position + distance / 2;
        int left = 128 - (position + 8) / 16;
        require(at < trace.frames.size(), "Audio did not ease in immediately");
        auto const& frame = trace.frames[at++];
        for(int x = left; x < 128; ++x)
            require(!pixel(frame, x, 0) &&
                        pixel(frame, x, 1) == (x > left && x < left + AUDIO_WIDTH - 1),
                    "Audio did not ease in from the right");
        for(unsigned page = 0; page < 8; ++page)
            require(frame.pixels[page * 128 + OUTSIDE_AUDIO] ==
                        faded_world.pixels[page * 128 + OUTSIDE_AUDIO],
                    "Audio changed the world's half fade");
    } while(position != AUDIO_WIDTH * 16);
}

static void verify_audio_options(Device const& d, unsigned music, unsigned sfx) {
    auto const& ram = d.ab->core_state.cpu.data;
    require(ram[0xa71] == music && ram[0xa72] == sfx,
            "Audio did not apply independent audio settings");
    require(ram[0xa17] == 128, "Audio changed the default shared master gain");
}

static void verify_options(Device& d, fs::path const& out) {
    require(d.state().options.music == 15 && d.state().options.sfx == 15 &&
                !d.state().options.disabled,
            "new game did not initialize audio defaults");
    verify_audio_options(d, 255, 255);
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    auto frozen = d.state();
    auto serial = d.serial();
    {
        FadeTrace trace(d);
        d.advance(0, 800000);
        d.tap(BTN_A);
        d.advance(0, 9600000);
        verify_options_handoff(trace);
    }
    d.capture(out / "options.pgm");
    require(d.music_enabled(), "opening Audio toggled its Enable setting");
    d.tap(BTN_A);
    require(d.state().options.disabled && !d.music_enabled(),
            "disabling audio did not stop playback");
    verify_audio_options(d, 255, 255);
    d.capture(out / "options-disabled.pgm");
    d.tap(BTN_DOWN);
    d.tap(BTN_LEFT);
    verify_audio_options(d, 238, 255);
    require(!d.music_enabled(), "adjusting a slider re-enabled audio");
    d.tap(BTN_UP);
    d.tap(BTN_A);
    require(!d.state().options.disabled && d.music_enabled(),
            "enabling audio did not bring back playback");
    verify_audio_options(d, 238, 255);
    d.tap(BTN_DOWN);
    for(unsigned i = 0; i < 17; ++i)
        d.tap(BTN_LEFT);
    verify_audio_options(d, 0, 255);
    d.capture(out / "options-music-muted.pgm");
    d.advance(BTN_RIGHT, 32000000);
    d.advance(0, 800000);
    verify_audio_options(d, 255, 255);
    require(d.state().options.music == 15, "music did not reach 100 percent");
    d.tap(BTN_RIGHT);
    verify_audio_options(d, 255, 255);
    d.capture(out / "options-music-100.pgm");

    d.tap(BTN_DOWN);
    d.tap(BTN_LEFT);
    d.tap(BTN_LEFT);
    verify_audio_options(d, 255, 221);
    for(unsigned i = 0; i < 17; ++i)
        d.tap(BTN_LEFT);
    verify_audio_options(d, 255, 0);
    d.advance(BTN_RIGHT, 32000000);
    d.advance(0, 800000);
    verify_audio_options(d, 255, 255);
    require(d.state().options.sfx == 15, "SFX did not reach 100 percent");
    d.tap(BTN_RIGHT);
    verify_audio_options(d, 255, 255);

    d.tap(BTN_DOWN); // Wrap to Enable.
    d.tap(BTN_UP); // Wrap back to SFX.
    d.tap(BTN_LEFT);
    verify_audio_options(d, 255, 238);
    d.tap(BTN_RIGHT);
    d.tap(BTN_A);
    auto paused = d.state();
    require(d.serial() == serial && !memcmp(&paused, &frozen, sizeof(Game)),
            "Audio advanced or altered the paused world");
    d.tap(BTN_B);
    d.frame();
    require(d.serial() != serial, "B from Audio did not return directly to gameplay");
}

static void set_test_options(Device& d) {
    open_audio(d);
    d.tap(BTN_DOWN);
    for(unsigned i = 0; i < 3; ++i)
        d.tap(BTN_LEFT);
    d.tap(BTN_DOWN);
    for(unsigned i = 0; i < 5; ++i)
        d.tap(BTN_LEFT);
    verify_audio_options(d, 204, 170);
    d.tap(BTN_B);
    d.frame();
}

static void verify_pause_party(Device& d, fs::path const& out) {
    d.tap(BTN_B);
    d.advance(0, 1600000);
    Game frozen = d.state();
    unsigned serial = d.serial();
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_A); // Map
    d.advance(0, 8000000);
    d.capture(out / "world-map.pgm");
    d.advance(BTN_RIGHT | BTN_DOWN, 16000000);
    d.advance(BTN_RIGHT, 32000000);
    d.advance(0, 800000);
    d.capture(out / "world-map-scrolled.pgm");
    Game mapped = d.state();
    require(!memcmp(&frozen, &mapped, sizeof(Game)), "Map changed paused game state");
    d.verify_music();
    d.tap(BTN_B);
    d.advance(0, 8000000);
    require(d.serial() != serial, "Map did not return directly to gameplay");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    frozen = d.state();
    serial = d.serial();
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_A); // Journal
    d.advance(0, 8000000);
    Game journal = d.state();
    require(!memcmp(&frozen, &journal, sizeof(Game)) && d.serial() == serial,
            "Journal changed paused game state");
    d.tap(BTN_B); // Journal returns directly to gameplay, where B reopens the pause menu.
    d.advance(0, 8000000);
    require(d.serial() != serial, "Journal B did not return directly to gameplay");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    frozen = d.state();
    serial = d.serial();
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP); // Party
    d.tap(BTN_A);
    d.advance(0, 8000000);
    Game shown = d.state();
    require(!memcmp(&frozen, &shown, sizeof(Game)), "Party changed paused game state");
    d.tap(BTN_B);
    d.advance(0, 8000000);
    require(d.serial() != serial, "Party B did not return directly to gameplay");
    // A on the overview opens the Specials category, and the panel stays open. Gameplay resumes only
    // when B has climbed back to the overview and closed the panel.
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_DOWN);
    d.tap(BTN_DOWN);
    d.tap(BTN_A);
    d.advance(0, 8000000);
    serial = d.serial();
    d.tap(BTN_A);
    d.advance(0, 8000000);
    require(d.serial() == serial, "Party A on the overview did not open a category");
    d.tap(BTN_B);
    d.advance(0, 800000);
    require(d.serial() == serial, "Party B from Specials closed the whole panel");
    d.tap(BTN_B);
    d.advance(0, 8000000);
    require(d.serial() != serial, "Party B from the overview did not return to gameplay");
}

static void verify_perk_choice(Device& d, fs::path const& out) {
    Game milestone = d.state();
    milestone.party.members[0].level = 2;
    milestone.party.members[0].hp = 8;
    d.set_state(milestone);
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.capture(out / "pause-perk-pending.pgm");
    d.tap(BTN_DOWN);
    d.tap(BTN_DOWN);
    d.tap(BTN_A); // Party
    d.advance(0, 8000000);
    d.capture(out / "perk-overview.pgm");
    d.tap(BTN_DOWN);
    d.tap(BTN_A); // Perks
    d.tap(BTN_A); // Movement track
    d.tap(BTN_A); // Inspect Hold Together
    d.advance(BTN_A, 8000000); // Open confirmation and hold A across multiple frames.
    require(d.state().party.members[0].perk_ranks == 0, "holding A learned the perk");
    d.capture(out / "perk-confirm.pgm");
    d.tap(BTN_B);
    require(d.state().party.members[0].perk_ranks == 0, "canceling changed the perk ranks");
    d.tap(BTN_A); // Confirmation
    d.tap(BTN_A); // Learn
    PartyMember learned = d.state().party.members[0];
    require(party_movement_perk_rank(learned) == 1 && party_attack_perk_rank(learned) == 0 &&
                party_unspent_perks(learned) == 0 && learned.hp == 8 && party_max_hp(learned) == 12,
            "confirmed Hold Together did not spend exactly one choice");
    d.capture(out / "perk-learned.pgm");
    d.tap(BTN_A); // Inspect the earned rank
    d.tap(BTN_A);
    require(d.state().party.members[0].perk_ranks == learned.perk_ranks,
            "another press learned an unavailable rank");
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.advance(0, 8000000);
}

static void start_rat_contact(Device& d);

static void grove_move_cursor(Device& d, GroveCell& cursor, GroveCell target);

static void verify_battle_menu(Device& d, fs::path const& out) {
    d.advance(0, 6400000);
    BattleState initial = d.battle_state();
    Game world = d.state();
    unsigned serial = d.serial();
    d.tap(BTN_B);
    d.advance(0, 3200000);
    require(pause_row_visible(d, 3) && !pause_row_visible(d, 4) && !pause_row_visible(d, 5),
            "battle pause menu did not hide exploration items and unavailable Load");
    d.capture(out / "battle-menu.pgm");
    auto unchanged = [&] {
        BattleState paused = d.battle_state();
        return !memcmp(&initial, &paused, sizeof(initial)) && d.serial() == serial;
    };
    // A quick second press is consumed, even when held past the guard.
    d.tap(BTN_UP); // New Game
    d.advance(BTN_A, 320000);
    d.advance(0, 320000);
    d.advance(BTN_A, 6400000);
    require(unchanged() && confirmation_visible(d),
            "early A accepted New Game or its confirmation was not centered");
    d.capture(out / "battle-new-game-confirmation.pgm");
    d.tap(BTN_B);
    require(unchanged() && !confirmation_visible(d),
            "cancelled New Game changed the battle or left its panel open");
    // B cancels immediately, including when pressed together with A during the guard. The press
    // lasts two frames, so that a frame samples it whatever the phase of the frame clock.
    d.tap(BTN_A);
    d.advance(BTN_A | BTN_B, 640000);
    d.advance(0, 800000);
    require(unchanged() && !confirmation_visible(d), "B did not cancel New Game confirmation");
    BattleState paused = d.battle_state();
    d.tap(BTN_DOWN); // Resume
    d.tap(BTN_DOWN); // Audio
    d.tap(BTN_A);
    d.advance(0, 9600000);
    d.capture(out / "battle-audio.pgm");
    d.tap(BTN_DOWN);
    d.tap(BTN_LEFT);
    verify_audio_options(d, 238, 255);
    d.tap(BTN_RIGHT);
    paused = d.battle_state();
    require(!memcmp(&initial, &paused, sizeof(initial)) && d.serial() == serial,
            "battle advanced while Audio was open");
    d.tap(BTN_B);
    d.advance(0, 6400000);
    paused = d.battle_state();
    require(!memcmp(&initial, &paused, sizeof(initial)), "Audio did not resume the same battle");

    auto wait_activation = [&] {
        for(unsigned frame = 0; d.battle_state().activations == 0; ++frame) {
            require(frame < 300, "battle pass did not resolve");
            d.advance(0, 320000);
        }
        d.advance(0, 160000); // Let the pass finish updating HP before its visual reaction.
        return d.battle_state();
    };
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Pass is available even with legal actions.
    d.advance(BTN_A, 320000);
    d.advance(0, 320000);
    // A fresh press inside the guard is consumed, never deferred until it expires.
    d.advance(BTN_A, 6400000);
    require(unchanged() && confirmation_visible(d), "early A accepted Pass confirmation");
    d.capture(out / "battle-pass-confirmation.pgm");
    d.tap(BTN_B);
    require(unchanged() && !confirmation_visible(d), "cancelled Pass consumed an activation");
    // Repeat and accept only with a fresh press after the guard.
    d.tap(BTN_A);
    d.advance(0, 4800000);
    require(unchanged() && confirmation_visible(d), "Pass ran before confirmation");
    d.tap(BTN_A);
    BattleState passed = wait_activation();
    require(passed.activations == 1 && passed.turn == BATTLE_ENEMY,
            "player Pass did not consume one activation");
    for(unsigned i = 0; i < initial.unit_count; ++i)
        require(passed.units[i].hp == initial.units[i].hp - (initial.units[i].team == BATTLE_PARTY),
                "player Pass did not damage every party member exactly once");
    // Restore before the short reaction ends so the ordinary Grove plan can still be exercised.
    d.set_battle(initial);
    d.advance(0, 8000000);

    BattleState blocked = initial;
    blocked.field = BATTLEFIELD_GROVE;
    blocked.turn = BATTLE_ENEMY;
    blocked.unit_count = 6;
    blocked.units[0] = {battle_cell(0, 0), 2, BATTLE_TEST_ARCHER, BATTLE_ENEMY};
    blocked.units[1] = {battle_cell(7, 3), 3, BATTLE_TEST_ARCHER, BATTLE_ENEMY};
    blocked.units[2] = {battle_cell(1, 0), 8, BATTLE_TEST_FIGHTER, BATTLE_PARTY};
    blocked.units[3] = {battle_cell(0, 1), 8, BATTLE_TEST_FIGHTER, BATTLE_PARTY};
    blocked.units[4] = {battle_cell(6, 3), 8, BATTLE_TEST_FIGHTER, BATTLE_PARTY};
    blocked.units[5] = {battle_cell(7, 2), 8, BATTLE_TEST_FIGHTER, BATTLE_PARTY};
    d.set_battle(blocked);
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_B); // Resume hands control back to the forced-pass check.
    passed = wait_activation();
    require(passed.activations == 1 && passed.turn == BATTLE_PARTY && passed.units[0].hp == 1 &&
                passed.units[1].hp == 2,
            "AI forced Pass did not damage its whole team");
    for(unsigned i = 2; i < blocked.unit_count; ++i)
        require(passed.units[i].hp == 8, "AI Pass damaged the opposing team");
    d.set_battle(initial);
    d.advance(0, 8000000);

    // This archer has legal moves, but its completed search prefers staying put and passing.
    BattleState waiting = initial;
    waiting.field = BATTLEFIELD_GROVE;
    waiting.turn = BATTLE_ENEMY;
    waiting.unit_count = 2;
    waiting.units[0] = {battle_cell(0, 0), 4, ENEMY_BRUTE, BATTLE_PARTY};
    waiting.units[1] = {battle_cell(0, 1), 12, BATTLE_TEST_ARCHER, BATTLE_ENEMY};
    d.set_battle(waiting);
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_B);
    passed = wait_activation();
    require(passed.turn == BATTLE_PARTY && passed.units[0].hp == 4 && passed.units[1].hp == 11 &&
                passed.units[1].cell == battle_cell(0, 1),
            "AI did not execute the voluntary Pass selected by its search");
    d.set_battle(initial);
    d.advance(0, 8000000);
    Game after = d.state();
    require(d.serial() == serial && !memcmp(&world, &after, sizeof(world)),
            "battle menu advanced exploration or changed saved options");
}

static void verify_game_over_title(Device& d, fs::path const& out, unsigned serial,
                                   std::vector<uint8_t> const& save) {
    d.advance(0, 1600000);
    require(d.battle_address() != 0 && d.prompt() == DIALOG_CLOSED,
            "the battle-ending input also dismissed the defeat screen");
    d.advance(BTN_A, 4000000);
    require(d.battle_address() == 0 && d.prompt() == DIALOG_CLOSED,
            "Game Over did not close the battle and dialog");
    d.advance(BTN_A, 4000000);
    require(d.serial() == serial, "defeat acknowledgment also dismissed the title");
    d.capture(out / "battle-defeat-title.pgm");
    d.advance(0, 1600000);
    bool const stored = (save[0] | (uint16_t)save[1] << 8) == sizeof(Game) && save[2] == SAVE_VERSION;
    if(stored) {
        d.tap(BTN_A);
        d.frame();
        if(d.prompt() != DIALOG_CLOSED) {
            read_dialog(d);
            d.frame();
        }
    } else {
        start_new_game(d);
    }
    require(d.serial() != serial, "title did not resume after a fresh A press");
    require(d.sector() == save, "Game Over changed the stored save");
    Game next = d.state();
    if(stored) {
        Game expected_save;
        memcpy(&expected_save, save.data() + 2, sizeof(Game));
        require(next.gold == expected_save.gold && next.player.x == expected_save.player.x &&
                    next.player.y == expected_save.player.y &&
                    !memcmp(&next.party, &expected_save.party, sizeof(Party)),
                "title did not load the saved party and location after Game Over");
    } else {
        require(next.player.x == positions::PlayerStart.x * TILE &&
                    next.player.y == positions::PlayerStart.y * TILE && next.party.count == 1 &&
                    next.party.members[0].hp == PARTY_BASE_HP,
                "title did not start a fresh party after Game Over");
    }
}

static void verify_battle_defeat(Device& d, fs::path const& out) {
    d.advance(0, 6400000);
    BattleState low_hp = d.battle_state();
    for(unsigned i = 0; i < low_hp.unit_count; ++i)
        if(low_hp.units[i].team == BATTLE_PARTY && low_hp.units[i].hp)
            low_hp.units[i].hp = BATTLE_MOVE_COST;
    d.set_battle(low_hp);
    auto save = d.sector();
    unsigned serial = d.serial();
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Pass spends the party's last HP.
    d.tap(BTN_A);
    d.advance(0, 4800000);
    d.tap(BTN_A);
    d.wait_for_battle(low_hp.activations);
    BattleState defeated = d.battle_state();
    require(defeated.ended && defeated.result == BATTLE_DEFEAT &&
                defeated.activations == low_hp.activations + 1 && d.serial() == serial,
            "a fatal Pass did not end the battle in defeat");
    d.capture(out / "battle-defeat.pgm");
    verify_game_over_title(d, out, serial, save);
}

// A map obstacle's defeat: the crystal cave's spikes rise beneath the traveler, the world stands
// still while they blink away, and Game Over leads to the title as a lost battle's does. The
// native tests cover the obstacles' rules.
static void verify_obstacle_defeat(Device& d, fs::path const& out) {
    TilePos const spikes = positions::CrystalCaveSpikesARegion.tile_at(0, 0);
    d.frame();
    Game g = d.state();
    g.area = AREA_CRYSTAL_CAVE;
    g.dimensions = {CRYSTAL_CAVE_WIDTH, CRYSTAL_CAVE_HEIGHT};
    g.player = {(uint16_t)(spikes.x * TILE), (uint16_t)(spikes.y * TILE + TILE / 2), SOUTH, 0};
    // The first field rises as its cycle starts.
    g.ticks = 254;
    memset(&g.npcs, 0, sizeof(g.npcs));
    g.npcs.entering = 1;
    d.set_state(g);
    d.prepare_next = true;
    d.frame();
    d.frame();
    require(d.state().ticks == 256, "the spikes struck before they rose");
    auto const save = d.sector();
    d.frame();
    unsigned const serial = d.serial();
    Game const struck = d.state();
    require(struck.ticks == 256, "the defeat did not hold the clock");
    // The blink takes 90 frames of 20 ms, and the panel follows it.
    d.advance(0, 100 * 320000);
    Game const held = d.state();
    require(d.serial() == serial && held.ticks == struck.ticks &&
                held.player.x == struck.player.x && held.player.y == struck.player.y,
            "the defeated world moved");
    d.capture(out / "obstacle-defeat.pgm");
    d.advance(BTN_A, 4000000);
    d.advance(0, 4000000);
    require(d.serial() == serial, "the defeat panel did not lead to the title");
    d.capture(out / "obstacle-defeat-title.pgm");
    d.advance(0, 1600000);
    require(d.sector() == save, "an obstacle's Game Over changed the stored save");
    // No save is stored in this scenario, so the title starts a new game.
    start_new_game(d);
    require(d.serial() != serial, "the title did not resume after the defeat");
}

static void verify_house_fades(Device& d) {
    Game original = d.state();
    place_player(
        d,
        {positions::AldenDoor.area, positions::AldenDoor.x, (uint8_t)(positions::AldenDoor.y + 1)},
        NORTH);
    d.advance(0, 1600000);
    require(d.state().can_interact, "house door did not become interactive");
    uint8_t door_tile = d.cached_tile(positions::AldenDoor.x, positions::AldenDoor.y);
    {
        d.measure_frames();
        FadeTrace trace(d);
        d.tap(BTN_A);
        d.advance(0, 4800000);
        trace.verify("house_entry");
    }
    Game inside = d.state();
    require(inside.area == positions::AldenExit.area &&
                inside.player.x == positions::AldenExit.x * TILE &&
                inside.player.y == (positions::AldenExit.y - 1) * TILE &&
                inside.player.facing == NORTH &&
                d.cached_tile(positions::AldenExit.x, positions::AldenExit.y) ==
                    HOUSE_TILE_EDGE_TOP_EXIT,
            "house entry revealed the wrong destination or tile cache");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    require(pause_row_visible(d, 6),
            "interior pause menu did not hide Map and Load");
    d.tap(BTN_B);
    d.frame();
    {
        d.measure_frames();
        FadeTrace trace(d);
        for(unsigned frames = 0; d.state().area == inside.area; ++frames) {
            require(frames < 2 * TILE, "walking onto the house exit did not teleport");
            d.frame(BTN_DOWN);
        }
        trace.verify("house_exit");
    }
    Game outside = d.state();
    require(outside.area == AREA_OUTDOOR && outside.player.x == positions::AldenDoor.x * TILE &&
                outside.player.y == (positions::AldenDoor.y + 1) * TILE &&
                outside.player.facing == SOUTH && !outside.player.walking &&
                d.cached_tile(positions::AldenDoor.x, positions::AldenDoor.y) == door_tile,
            "house exit revealed the wrong destination or tile cache");
    d.set_state(original);
    d.advance(0, 1600000);
}

// The cursor moves one tile per press, so moving it takes one press per tile.
static void grove_move_cursor(Device& d, GroveCell& cursor, GroveCell target) {
    while(cursor.x < target.x) {
        d.tap(BTN_RIGHT);
        ++cursor.x;
    }
    while(cursor.x > target.x) {
        d.tap(BTN_LEFT);
        --cursor.x;
    }
    while(cursor.y < target.y) {
        d.tap(BTN_DOWN);
        ++cursor.y;
    }
    while(cursor.y > target.y) {
        d.tap(BTN_UP);
        --cursor.y;
    }
}

// Starts a battle with the giant rat in Eliza's bedroom, whatever the story has reached.
static void place_rat_contact(Device& d) {
    d.frame();
    if(d.state().area != AREA_VILLAGE_INTERIORS)
        enter_house(d, positions::ElizaDoor);
    d.frame();
    Game world = d.state();
    for(FLAG flag : {FLAG_RAT_ACCEPTED, FLAG_RAT_SIGHTED, FLAG_CLASSES_CHOSEN})
        world.flags.set_flag(flag);
    // The rat lives, so its end has not been reported and the Supplies menu is still shut.
    for(FLAG flag : {FLAG_RAT_DEFEATED, FLAG_RAT_REPORTED, FLAG_MENU_SUPPLIES})
        world.flags.clear_flag(flag);
    world.player = {(uint16_t)(positions::RatNest.x * TILE - TILE - 2),
                    (uint16_t)(positions::RatNest.y * TILE), EAST, 0};
    world.npcs = {};
    world.npcs.entering = 1;
    d.set_state(world);
    d.frame();
    Game ready = d.state();
    auto* rat = std::find_if(ready.npcs.actors, ready.npcs.actors + NPC_CAPACITY,
                             [](Npc const& npc) { return npc.id == NPC_GIANT_RAT; });
    require(rat != ready.npcs.actors + NPC_CAPACITY, "the giant rat did not spawn via its chunk");
    // Hold the rat still beside the player while the frame and fade observers attach.
    rat->state = NPC_STATE_NONE;
    rat->behavior = NPC_STAND;
    rat->policy_pending &= (uint8_t)~NPC_FLAG_PURSUIT;
    rat->timer = 200;
    ready.player.x = (uint16_t)(rat->actor.x - FOOT_WIDTH);
    ready.player.y = rat->actor.y;
    d.set_state(ready);
}

static void start_rat_contact(Device& d) {
    place_rat_contact(d);
    d.tap(BTN_RIGHT);
    d.accept_formation();
}

#ifndef RPG_DEVICE_TEST_LIBRARY
#endif

// Interpreter audio RAM, as the runtime getters in runtime/lib/audio_state.c read it: the music
// status, the playing song's 24-bit start pointer, the music attenuation, and the saved
// attenuation and queued song of a song change's fade.
constexpr unsigned AUDIO_MUSIC_STATUS = 0xa4e;
constexpr unsigned AUDIO_MUSIC_START = 0xa50;
constexpr unsigned AUDIO_MUSIC_LOOP = 0xa6d;
constexpr unsigned AUDIO_MUSIC_VOLUME = 0xa71;
constexpr unsigned AUDIO_FADE_VOLUME = 0xa73;
constexpr unsigned AUDIO_FADE_SONG = 0xa74;

static void press_with_music_fade(Device& d);
static unsigned settled_song(Device& d);

// The battle entry fade, then every movement and attack, each of whose frames is held to the
// budget.
static void verify_battle_classes(Device& d, fs::path const& out) {
    // The entry's song change is checked against a settled song.
    settled_song(d);
    place_rat_contact(d);
    {
        d.measure_frames();
        FadeTrace trace(d);
        press_with_music_fade(d);
        trace.verify("battle_entry");
    }
    d.accept_formation();
    unsigned battle_song = settled_song(d);
    require(d.ab->core_state.cpu.data[AUDIO_MUSIC_LOOP], "the battle song does not loop");

    BattleState inspection = d.battle_state();
    GroveCell inspect_cursor{battle_column(inspection.units[0].cell),
                             battle_row(inspection.units[0].cell)};
    inspection.field = BATTLEFIELD_GROVE;
    inspection.units[0].cell = battle_cell(2, 1);
    inspection.units[1] = {battle_cell(5, 1), 10, ENEMY_SKELETON, BATTLE_ENEMY, 2};
    inspection.units[2] = {battle_cell(6, 2), 9, ENEMY_WOLF, BATTLE_ENEMY};
    inspection.unit_count = 3;
    d.set_battle(inspection);
    Game original = d.state();
    Game training = original;
    training.party.members[0].level = BATTLE_STARTER_LEVEL - 1;
    training.party.members[0].ap = 4;
    d.set_state(training);
    grove_move_cursor(d, inspect_cursor, {2, 1});
    d.capture(out / "battle_party_before_ap_unlock.pgm", true);
    training.party.members[0].level = BATTLE_STARTER_LEVEL;
    training.party.members[0].ap = 0;
    d.set_state(training);
    d.capture(out / "battle_party_ap_unlocked.pgm", true);
    d.set_state(original);
    grove_move_cursor(d, inspect_cursor, {5, 1});
    d.capture(out / "battle_enemy_ranks_and_ap.pgm");
    grove_move_cursor(d, inspect_cursor, {6, 2});
    d.capture(out / "battle_enemy_rank_zero.pgm");

    struct Case {
        char const* name;
        MOVEMENT_CLASS movement;
        ATTACK_CLASS attack;
        uint8_t actor, target, victim, final_cell, actor_hp, victim_hp;
        bool special;
        uint8_t rank = 2;
        bool signature = false;
        uint8_t level = 0;
    };

    static constexpr Case CASES[] = {
        {"battle_before_starter", MOVEMENT_STEP, ATTACK_STRIKE, battle_cell(2, 1),
         battle_cell(3, 1), battle_cell(3, 1), battle_cell(2, 1), 8, 7, false, 0, false, 2},
        {"battle_starter_unlocked", MOVEMENT_STEP, ATTACK_STRIKE, battle_cell(2, 1),
         battle_cell(3, 1), battle_cell(3, 1), battle_cell(2, 1), 8, 4, true, 0, false, 3},
        {"battle_step", MOVEMENT_STEP, ATTACK_STRIKE, battle_cell(1, 1), battle_cell(2, 1),
         battle_cell(3, 1), battle_cell(2, 1), 8, 9, false},
        {"battle_charge", MOVEMENT_CHARGE, ATTACK_STRIKE, battle_cell(1, 1), battle_cell(3, 1),
         battle_cell(4, 1), battle_cell(3, 1), 7, 7, false},
        {"battle_vault", MOVEMENT_VAULT, ATTACK_STRIKE, battle_cell(1, 1), battle_cell(3, 1),
         battle_cell(2, 1), battle_cell(3, 1), 7, 7, false},
        {"battle_glide", MOVEMENT_GLIDE, ATTACK_STRIKE, battle_cell(1, 0), battle_cell(3, 2),
         battle_cell(3, 1), battle_cell(3, 2), 7, 8, false},
        {"battle_arc", MOVEMENT_STEP, ATTACK_ARC, battle_cell(2, 0), battle_cell(4, 2),
         battle_cell(4, 2), battle_cell(2, 0), 8, 2, true},
        {"battle_drain", MOVEMENT_STEP, ATTACK_DRAIN, battle_cell(2, 1), battle_cell(3, 1),
         battle_cell(3, 1), battle_cell(2, 1), 11, 3, true, 3},
        {"battle_reach", MOVEMENT_STEP, ATTACK_REACH, battle_cell(1, 1), battle_cell(3, 1),
         battle_cell(3, 1), battle_cell(1, 1), 8, 4, true, 3},
        {"battle_recoil", MOVEMENT_LEAP, ATTACK_RECOIL, battle_cell(2, 1), battle_cell(3, 1),
         battle_cell(3, 1), battle_cell(1, 1), 8, 3, true},
        {"battle_flank", MOVEMENT_STEP, ATTACK_FLANK, battle_cell(2, 1), battle_cell(3, 1),
         battle_cell(3, 1), battle_cell(2, 1), 8, 4, false},
        {"battle_blast", MOVEMENT_STEP, ATTACK_BLAST, battle_cell(2, 1), battle_cell(5, 1),
         battle_cell(5, 1), battle_cell(2, 1), 8, 4, true, 3},
        {"battle_trample", MOVEMENT_CHARGE, ATTACK_STRIKE, battle_cell(1, 1), battle_cell(3, 1),
         battle_cell(2, 1), battle_cell(3, 1), 7, 7, false, 4},
        {"battle_throughshot", MOVEMENT_STEP, ATTACK_SHOOT, battle_cell(0, 1), battle_cell(5, 1),
         battle_cell(5, 1), battle_cell(0, 1), 8, 1, true, 4},
        {"battle_split_shot", MOVEMENT_STEP, ATTACK_SHOOT, battle_cell(1, 1), battle_cell(5, 1),
         battle_cell(5, 1), battle_cell(1, 1), 8, 4, true, 4, true},
        {"battle_breach_cut", MOVEMENT_STEP, ATTACK_STRIKE, battle_cell(2, 1), battle_cell(3, 1),
         battle_cell(3, 1), battle_cell(3, 1), 8, 0, true, 4, true},
    };
    for(auto const& test : CASES) {
        Game world = d.state();
        PartyMember& member = world.party.members[0];
        member.movement_class = test.movement;
        member.attack_class = test.attack;
        member.level = test.level ? test.level : (uint8_t)(2 * test.rank);
        member.ap = 4;
        member.perk_ranks = test.target == test.victim ? (uint8_t)(test.rank << 3) : test.rank;
        d.set_state(world);

        BattleState state{};
        state.field = BATTLEFIELD_GROVE;
        state.turn = BATTLE_PARTY;
        state.units[0] = BattleUnit{test.actor, 8, battle_party_id(0), BATTLE_PARTY};
        state.units[1] = BattleUnit{test.victim, 10, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
        state.units[2] = BattleUnit{battle_cell(7, 3), 10, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
        state.unit_count = 3;
        if(test.attack == ATTACK_SHOOT)
            state.units[2].cell = battle_cell(7, 1);
        if(test.signature && test.attack == ATTACK_SHOOT) {
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(5, 0), 10, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(5, 2), 10, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
        }
        if(test.attack == ATTACK_FLANK) {
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(3, 0), 10, BATTLE_TEST_FIGHTER, BATTLE_PARTY};
        }
        if(test.attack == ATTACK_REACH) {
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(2, 1), 10, BATTLE_TEST_FIGHTER, BATTLE_PARTY};
        }
        if(test.attack == ATTACK_BLAST) {
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(5, 2), 1, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(6, 1), 10, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
            state.units[state.unit_count++] =
                BattleUnit{battle_cell(4, 2), 10, BATTLE_TEST_FIGHTER, BATTLE_ENEMY};
        }
        d.set_battle(state);
        for(unsigned i = 1; i < BATTLE_COLUMNS; ++i)
            d.tap(BTN_LEFT);
        for(unsigned i = 1; i < BATTLE_ROWS; ++i)
            d.tap(BTN_UP);
        GroveCell cursor{0, 0};
        grove_move_cursor(d, cursor, {battle_column(test.actor), battle_row(test.actor)});
        d.tap(BTN_A);
        grove_move_cursor(d, cursor, {battle_column(test.target), battle_row(test.target)});
        if(test.target == test.victim && member.level >= BATTLE_STARTER_LEVEL) {
            d.tap(BTN_A);
            require(!d.battle_state().activations && d.state().party.members[0].ap == 4,
                    "opening the attack offer consumed the action");
            if(test.signature)
                d.tap(BTN_UP); // Wrap from Attack to the third row.
            else if(test.special)
                d.tap(BTN_DOWN);
        }

        {
            // The player's input and whole animation, which end before the AI thinks.
            d.measure_frames();
            d.advance(BTN_A, 320000);
            uint64_t capture_after = test.target == test.victim ? 4800000 : 1200000;
            d.advance(0, capture_after);
            d.capture(out / (std::string(test.name) + ".pgm"));
            d.advance(0, 20680000 - capture_after);
            require(d.measured.frames > 1, "battle action drew no animation frames");
            report_frames(test.name, d);
        }
        auto resolved = d.battle_state();
        require(resolved.activations == 1 && resolved.turn == BATTLE_ENEMY &&
                    resolved.units[0].cell == test.final_cell &&
                    resolved.units[0].hp == test.actor_hp &&
                    resolved.units[1].hp == test.victim_hp &&
                    d.state().party.members[0].ap == (test.signature ? 1 : test.special ? 2 : 4),
                (std::string(test.name) + " did not resolve from player input").c_str());
        if(test.attack == ATTACK_REACH)
            require(resolved.units[1].cell == battle_cell(4, 1) && resolved.units[3].hp == 10,
                    "Driving Thrust did not pass through its ally and push the target");
        if(test.attack == ATTACK_BLAST)
            require(!resolved.units[3].hp && resolved.units[4].hp == 8 && resolved.units[5].hp == 9,
                    "Detonation did not apply orthogonal and diagonal splash damage");
        if(test.signature && test.attack == ATTACK_SHOOT)
            require(resolved.units[2].hp == 5 && resolved.units[3].hp == 4 &&
                        resolved.units[4].hp == 4,
                    "Split Shot did not apply full lateral hits and retain Throughshot");
        else if(test.attack == ATTACK_SHOOT)
            require(resolved.units[2].hp == 1, "Throughshot did not hit beyond its selected target");
        d.wait_for_battle(1);
    }
    require(settled_song(d) == battle_song, "the battle changed its song");
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"new combat classes through battle input\"}\n";
}

static void play_grove_battle(Device& d, bool verify_transition = false,
                              fs::path const* level_up_capture = nullptr) {
    uint16_t gold_before = d.state().gold;
    if(level_up_capture) {
        Game near_level = d.state();
        near_level.party.members[0].experience = 8;
        d.set_state(near_level);
    }
    d.wait_for_battle();
    BattleState fixture;
    battle_fixture_begin(fixture, &BATTLE_TEST_GROVE);
    // The archer finishes the brute. The wolf has no target in reach, so its last HP pays for
    // a move or Pass. Either reply gives a victory resolved on the enemy's turn.
    fixture.units[2].hp = 1;
    fixture.units[3].hp = 3;
    d.set_battle(fixture);
    // Replacing BattleState does not reset the screen's cursor after menu fixtures.
    // Clamp it to a known corner before selecting the archer.
    for(unsigned i = 1; i < BATTLE_COLUMNS; ++i)
        d.tap(BTN_LEFT);
    for(unsigned i = 1; i < BATTLE_ROWS; ++i)
        d.tap(BTN_UP);
    GroveCell cursor{0, 0};
    grove_move_cursor(d, cursor, {1, 2});
    d.tap(BTN_A);
    grove_move_cursor(d, cursor, {5, 2});
    d.tap(BTN_A);
    d.wait_for_battle(fixture.activations);
    BattleState won = d.battle_state();
    require(won.ended && won.result == BATTLE_VICTORY && won.turn == BATTLE_ENEMY &&
                won.activations == fixture.activations + 2,
            "grove battle did not reach victory on the enemy's reply");
    // Each results page waits for its own fresh A.
    d.advance(0, 1600000);
    uint16_t gold_after = gold_before <= UINT16_MAX - 6 ? gold_before + 6 : UINT16_MAX;
    require(d.state().gold == gold_after, "Grove victory did not credit six gold");
    if(level_up_capture) {
        d.capture(level_up_capture->parent_path() / "victory-rewards.pgm");
        d.advance(BTN_A, 3200000);
        require(d.battle_address() != 0 && d.prompt() == DIALOG_CLOSED &&
                    d.state().gold == gold_after,
                "held A skipped the level-up notice or repeated the reward");
        require(d.ab->core_state.cpu.data[AUDIO_SFX_STATUS] != 0,
                "the battle's level-up notice appeared without a sound");
        d.advance(0);
        auto rewarded = d.state().party.members[0];
        require(rewarded.level == 2 && party_unspent_perks(rewarded) == 1,
                "battle victory did not earn a level and leave the perk choice pending");
        d.capture(*level_up_capture);
    }
    if(verify_transition) {
        d.measure_frames();
        FadeTrace trace(d);
        auto frozen = d.state();
        d.tap(BTN_A);
        d.advance(0, 4000000);
        trace.verify("battle_exit");
        auto resumed = d.state();
        require(resumed.player.x == frozen.player.x && resumed.player.y == frozen.player.y &&
                    resumed.area == frozen.area, "battle exit moved the player");
    } else {
        d.tap(BTN_A);
        d.advance(0, 4000000);
    }
    Game resumed = d.state();
    require(d.prompt() == DIALOG_CLOSED && resumed.gold == gold_after &&
                resumed.flags.get_flag(FLAG_RAT_DEFEATED) && !resumed.practice_timer,
            "the victory did not persist before returning to exploration");
    for(auto const& npc : resumed.npcs.actors)
        require(npc.id != NPC_GIANT_RAT, "the defeated rat remained active");
}

#ifndef RPG_DEVICE_TEST_LIBRARY
static unsigned audio_pointer(Device const& d, unsigned address) {
    auto const& ram = d.ab->core_state.cpu.data;
    return ram[address] | (unsigned)ram[address + 1] << 8 | (unsigned)ram[address + 2] << 16;
}

// Waits out a song change, which fades the old song away before the new one starts, and returns
// the start pointer of the song that plays afterwards.
static unsigned settled_song(Device& d) {
    d.advance(0, 24000000);
    auto const& ram = d.ab->core_state.cpu.data;
    require(ram[AUDIO_MUSIC_STATUS] != 0 && ram[AUDIO_FADE_VOLUME] == 0,
            "song change did not finish");
    return audio_pointer(d, AUDIO_MUSIC_START);
}

#include "battle_recordings.inc"

// Opens the pause menu with its cursor on Jukebox, while no save exists.
static void point_at_jukebox(Device& d) {
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Audio
    d.tap(BTN_UP); // Jukebox
}

// Stands in for a song reaching its end, which stops the music, and returns the song that starts in
// the frames after it.
static unsigned end_song(Device& d) {
    auto& ram = d.ab->core_state.cpu.data;
    ram[AUDIO_MUSIC_STATUS] = 0;
    d.advance(0, 1600000);
    require(ram[AUDIO_MUSIC_STATUS] != 0, "no song followed the one that ended");
    return audio_pointer(d, AUDIO_MUSIC_START);
}

// The peaceful songs take turns: each plays once and another follows it. Returns the `count` songs
// of the player's surroundings.
static std::set<unsigned> verify_shuffle(Device& d, unsigned count) {
    auto const& ram = d.ab->core_state.cpu.data;
    unsigned song = settled_song(d);
    std::set<unsigned> songs{song};
    for(unsigned i = 0; i < 12; ++i) {
        require(!ram[AUDIO_MUSIC_LOOP], "a peaceful song loops");
        unsigned next = end_song(d);
        require(next != song, "the shuffle repeated the song that ended");
        songs.insert(song = next);
    }
    require(songs.size() == count, "the peaceful songs did not take turns");
    return songs;
}

// The village loops its own song, which its houses carry on and walking out leaves behind. The
// abbey has a song of its own.
static void verify_area_music(Device& d) {
    Game original = d.state();
    place_player(d, positions::PlayerStart, SOUTH);
    std::set<unsigned> const wilds = verify_shuffle(d, 2);

    TilePos const street{positions::AldenDoor.area, positions::AldenDoor.x,
                         (uint8_t)(positions::AldenDoor.y + 1)};
    place_player(d, street, NORTH);
    auto const& ram = d.ab->core_state.cpu.data;
    unsigned const song = settled_song(d);
    require(!wilds.count(song) && ram[AUDIO_MUSIC_LOOP], "the village did not loop its own song");

    enter_house(d, positions::AldenDoor);
    require(settled_song(d) == song, "entering a house changed the song");
    summary("indoor_music", d, 30);
    leave_house(d, positions::AldenExit);
    require(settled_song(d) == song, "leaving a house changed the song");

    place_player(d, positions::PlayerStart, SOUTH);
    require(wilds.count(settled_song(d)), "the village's song followed the player out");

    // The abbey has one song, which loops, out of doors and in.
    place_player(d,
                 {positions::ChurchDoor.area, positions::ChurchDoor.x,
                  (uint8_t)(positions::ChurchDoor.y + 1)},
                 NORTH);
    unsigned const vespers = settled_song(d);
    require(!wilds.count(vespers) && vespers != song && ram[AUDIO_MUSIC_LOOP],
            "the abbey did not loop its own song");
    enter_house(d, positions::ChurchDoor, AREA_ABBEY_INTERIORS);
    require(settled_song(d) == vespers, "entering the church changed the song");
    leave_house(d, positions::ChurchExit);
    require(settled_song(d) == vespers, "leaving the church changed the song");
    place_player(d, positions::PlayerStart, SOUTH);
    require(wilds.count(settled_song(d)), "the abbey's song followed the player out");
    d.set_state(original);
    d.advance(0, 1600000);
}

// Moves the jukebox's cursor one row at a time, playing each, to the first song that satisfies the
// test.
template <class Test> static unsigned play_song_where(Device& d, uint8_t button, Test test) {
    for(unsigned row = 0; row < MUSIC_COUNT; ++row) {
        d.tap(button);
        d.tap(BTN_A);
        unsigned song = settled_song(d);
        if(test(song))
            return song;
    }
    throw std::runtime_error("the jukebox did not play the chosen song");
}

// A on the Map screen offers the player's own marker, which takes the tracked quest's place. B
// cancels and leaves the map open. The marker stays for the save that follows.
static void verify_map_marker(Device& d, fs::path const& out) {
    Game tracked = d.state();
    tracked.selected_quest = QUEST_GO_HOME;
    d.set_state(tracked);
    d.frame();
    d.tap(BTN_B);
    for(unsigned i = 0; i < 4; ++i)
        d.tap(BTN_UP); // New Game, Audio, Jukebox, Map
    d.tap(BTN_A);
    d.advance(0, 8000000);

    d.tap(BTN_A);
    d.capture(out / "map-popup-place.pgm");
    d.tap(BTN_A); // Place marker
    Game const placed = d.state();
    require(placed.custom_marker && placed.selected_quest == QUEST_NONE,
            "placing a marker did not take the tracked quest's place");
    d.capture(out / "map-marker.pgm");
    d.advance(BTN_RIGHT | BTN_DOWN, 16000000);
    d.advance(0, 800000);
    d.tap(BTN_A);
    d.capture(out / "map-popup-marked.pgm");
    d.tap(BTN_B);
    require(d.state().custom_marker == placed.custom_marker, "B changed the marker");
    d.tap(BTN_A);
    d.tap(BTN_A); // Move marker
    Game const moved = d.state();
    require(moved.custom_marker && moved.custom_marker != placed.custom_marker,
            "the marker did not move to the cursor");
    d.tap(BTN_A);
    d.tap(BTN_DOWN);
    d.tap(BTN_A); // Delete marker
    require(!d.state().custom_marker, "the marker was not deleted");
    d.tap(BTN_A);
    d.tap(BTN_A); // Place marker
    require(d.state().custom_marker == moved.custom_marker, "the marker was not placed again");
    d.tap(BTN_B);
    d.advance(0, 8000000);
    d.capture(out / "marker-arrow.pgm");
}

// The jukebox plays any song over the frozen world, stops it, turns sound on, and gives the area
// its song back. Its slides stay within the frame budget.
static void verify_jukebox(Device& d, fs::path const& out) {
    auto const& ram = d.ab->core_state.cpu.data;
    std::set<unsigned> const peaceful = verify_shuffle(d, 2); // A new game starts in the wilds.
    auto other = [&](unsigned song) { return !peaceful.count(song); };
    point_at_jukebox(d);
    {
        Interaction timing(d);
        d.tap(BTN_A); // The list opens with its cursor on the area's song.
        d.advance(0, 3200000);
        timing.verify("jukebox_open");
    }
    require(ram[AUDIO_MUSIC_LOOP], "the song can end behind the open jukebox");
    auto ticks = d.state().ticks;
    unsigned serial = d.serial();
    unsigned chosen = play_song_where(d, BTN_DOWN, other);
    require(ram[AUDIO_MUSIC_LOOP], "a song chosen in the jukebox does not loop");
    d.capture(out / "jukebox.pgm");

    d.tap(BTN_A);
    require(!ram[AUDIO_MUSIC_STATUS], "the jukebox did not stop the playing song");
    d.tap(BTN_A);
    require(settled_song(d) == chosen, "the jukebox did not restart a stopped song");

    // A stop during a song change must not leave the music at the faded level.
    uint8_t volume = ram[AUDIO_MUSIC_VOLUME];
    d.tap(BTN_DOWN);
    d.tap(BTN_A);
    require(ram[AUDIO_FADE_VOLUME] != 0, "the song change ended before it could be stopped");
    d.tap(BTN_A);
    require(!ram[AUDIO_MUSIC_STATUS] && ram[AUDIO_MUSIC_VOLUME] == volume,
            "stopping a song change left the music faded");
    require(d.serial() == serial && d.state().ticks == ticks,
            "the jukebox advanced the paused world");
    {
        Interaction timing(d);
        d.tap(BTN_B);
        d.advance(0, 3200000);
        timing.verify("jukebox_close");
    }
    require(d.serial() != serial, "B from the jukebox did not return directly to gameplay");
    unsigned before = settled_song(d);
    require(peaceful.count(before) && !ram[AUDIO_MUSIC_LOOP],
            "leaving the jukebox did not return to the peaceful songs");

    open_audio(d);
    d.tap(BTN_A); // Sound off.
    d.tap(BTN_B);
    d.advance(0, 3200000);
    require(!d.music_enabled(), "Audio did not turn the sound off");
    point_at_jukebox(d);
    d.tap(BTN_A);
    d.advance(0, 3200000);
    d.tap(BTN_UP);
    d.tap(BTN_A);
    unsigned turned_on = settled_song(d);
    require(!d.state().options.disabled && d.music_enabled() && turned_on != before,
            "the jukebox did not turn the sound on with the chosen song");

    // A peaceful song chosen here carries on outside, and the shuffle takes over when it ends.
    unsigned pick = play_song_where(
        d, BTN_UP, [&](unsigned song) { return song != before && peaceful.count(song); });
    d.tap(BTN_B);
    d.advance(0, 3200000);
    require(settled_song(d) == pick && !ram[AUDIO_MUSIC_LOOP],
            "the chosen peaceful song did not carry on");
    require(end_song(d) != pick, "the shuffle did not follow the chosen song");
}

// How the effect stream behaved over a stretch of emulated time.
struct SfxWatch {
    std::vector<uint64_t> runs; // The cycles of each separate run of an effect playing.
    uint64_t gap = 0;           // The longest silence between two runs.
};

// Runs the device with buttons held, and stops after `cycles` or, when `wanted` runs have played,
// as soon as the last of them ends.
static SfxWatch watch_sfx(Device& d, uint8_t held, uint64_t cycles, unsigned wanted = 0) {
    auto& cpu = d.ab->core_state.cpu;
    SfxWatch watch;
    d.buttons = held;
    uint64_t end = cpu.cycle_count + cycles, last = cpu.cycle_count, quiet_since = last;
    bool was = cpu.data[AUDIO_SFX_STATUS] != 0;
    while(cpu.cycle_count < end) {
        d.step();
        bool now = cpu.data[AUDIO_SFX_STATUS] != 0;
        uint64_t elapsed = cpu.cycle_count - last;
        last = cpu.cycle_count;
        if(now && !was) {
            if(!watch.runs.empty())
                watch.gap = std::max(watch.gap, cpu.cycle_count - quiet_since);
            watch.runs.push_back(0);
        }
        if(now)
            watch.runs.back() += elapsed;
        if(was && !now) {
            quiet_since = cpu.cycle_count;
            if(wanted && watch.runs.size() >= wanted)
                break;
        }
        was = now;
    }
    return watch;
}

// Lets an effect that is already playing finish, so a watch starts from silence.
static void wait_for_quiet_sfx(Device& d) {
    for(unsigned i = 0; d.ab->core_state.cpu.data[AUDIO_SFX_STATUS]; ++i) {
        require(i < 200, "an effect never ended");
        d.advance(0, 160000);
    }
}

constexpr uint64_t CYCLES_PER_MS = 16000;

// Menus tick as the cursor moves through them, and answer a cancel with a longer note.
static void verify_menu_sounds(Device& d) {
    wait_for_quiet_sfx(d);
    d.advance(0, 800000);

    // Opening the pause menu ticks once, and every move through its list ticks once.
    SfxWatch open = watch_sfx(d, BTN_B, 4800000, 1);
    require(open.runs.size() == 1 && open.runs[0] > 10 * CYCLES_PER_MS &&
                open.runs[0] < 70 * CYCLES_PER_MS,
            "opening the pause menu did not tick");
    d.advance(0, 1600000);
    for(unsigned i = 0; i < 4; ++i) {
        SfxWatch step = watch_sfx(d, BTN_DOWN, 4800000, 1);
        require(step.runs.size() == 1 && step.runs[0] > 10 * CYCLES_PER_MS &&
                    step.runs[0] < 70 * CYCLES_PER_MS,
                "moving the pause menu cursor did not tick once");
        d.advance(0, 1600000);
    }
    // Closing the menu is a cancel, the longer falling chirp.
    SfxWatch close = watch_sfx(d, BTN_B, 6400000, 1);
    require(close.runs.size() == 1 && close.runs[0] > 75 * CYCLES_PER_MS,
            "closing the pause menu did not play the cancel sound");
    d.advance(0, 3200000);
}

// A gust that reaches the player is heard as wind, which is long and soft, and no effect plays when
// the SFX option is zero, because a muted effect would still take the music's voices.
static void verify_ambient_sounds(Device& d) {
    Game spawn = d.state();
    require(spawn.area == AREA_OUTDOOR, "the wind test starts outdoors");

    // Listen in front of a house door, where paving and walls leave the gust little grass to bend.
    d.frame();
    Game street = d.state();
    street.player = {(uint16_t)(positions::AldenDoor.x * TILE),
                     (uint16_t)((positions::AldenDoor.y + 1) * TILE), NORTH, 0};
    street.npcs.entering = 1;
    d.set_state(street);
    d.advance(0, 1600000);
    street = d.state();
    uint8_t px = (uint8_t)((street.player.x + FOOT_CENTER_X) >> TILE_SHIFT);
    uint8_t py = (uint8_t)((street.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);

    // A moment when the gust line reaches the player, with no other sound due near it, so that
    // the wind is the only effect that the soundscape starts.
    auto quiet_near = [](uint16_t ticks) {
        for(int offset = -8; offset <= 64; ++offset) {
            uint16_t moment = (uint16_t)(ticks + offset);
            if(sound_due(moment))
                return false;
        }
        return true;
    };
    uint16_t gust = (uint16_t)(street.ticks + 32);
    for(;; ++gust)
        if(wind_passes(gust, px, py) && quiet_near(gust))
            break;

    for(bool muted : {false, true}) {
        wait_for_quiet_sfx(d);
        d.frame();
        Game g = d.state();
        g.ticks = (uint16_t)(gust - 4);
        g.options.sfx = muted ? 0 : spawn.options.sfx;
        g.player.walking = 0;
        d.set_state(g);
        SfxWatch wind = watch_sfx(d, 0, 24000000, 1);
        if(muted) {
            require(wind.runs.empty(), "a muted SFX option still played an effect");
        } else {
            require(wind.runs.size() == 1 && wind.runs[0] > 600 * CYCLES_PER_MS,
                    "the gust that reached the player was not heard as wind");
        }
        d.advance(0, 1600000);
    }
    d.frame();
    d.set_state(spawn);
    d.advance(0, 1600000);
}

// A boulder grinds as it rolls, and a push that cannot move it answers with a short tone.
static void verify_boulder_sounds(Device& d) {
    Game original = d.state();
    auto stand = [&](TilePos cell, DIRECTION facing) {
        place_player(d, cell, facing);
        d.advance(0, 1600000);
        wait_for_quiet_sfx(d);
        d.advance(0, 800000);
    };
    auto resting = [&](NPC_ID id, TilePos cell) {
        Npc boulder = find_actor(d, id);
        return boulder.id == id && boulder.actor.x == cell.x * TILE &&
               boulder.actor.y == cell.y * TILE;
    };
    constexpr TilePos a = positions::BoulderA, c = positions::BoulderC;

    // The boulder west of C blocks a push from its east side.
    stand({c.area, (uint8_t)(c.x + 1), c.y}, WEST);
    require(d.state().can_interact, "the boulder did not become interactive");
    SfxWatch blocked = watch_sfx(d, BTN_A, 16000000, 1);
    require(blocked.runs.size() == 1 && blocked.runs[0] < 300 * CYCLES_PER_MS,
            "a blocked push did not answer with a short tone");
    require(resting(NPC_BOULDER_C, c), "a blocked boulder moved");

    stand({a.area, a.x, (uint8_t)(a.y - 1)}, SOUTH);
    // The boulder slides a tile at one pixel per 20 ms frame. Its sound lasts as long, within
    // the frame in which the push is made.
    constexpr uint64_t SLIDE = TILE * 20 * CYCLES_PER_MS;
    SfxWatch pushed = watch_sfx(d, BTN_A, 32000000, 1);
    require(pushed.runs.size() == 1 && pushed.runs[0] > SLIDE * 3 / 4,
            "a rolling boulder was not heard grinding");
    require(pushed.runs[0] <= SLIDE + 20 * CYCLES_PER_MS, "the grinding outlasted the roll");
    d.advance(0, 1600000);
    require(resting(NPC_BOULDER_A, {a.area, a.x, (uint8_t)(a.y + 1)}),
            "the boulder did not roll one tile");
    d.set_state(original);
    d.advance(0, 1600000);
}

// Menus tick, a gust is heard as wind, and boulders grind or refuse.
static void verify_sounds(Device& d) {
    verify_menu_sounds(d);
    verify_ambient_sounds(d);
    verify_boulder_sounds(d);
}

static void press_with_music_fade(Device& d) {
    struct Trace {
        Device& device;
        std::vector<uint8_t> levels;
        uint8_t previous;
        void (*observer)(void*, bool);
        void* observer_context;
    } trace{d, {}, 255, d.cycle_observer, d.observer_context};

    d.observer_context = &trace;
    d.cycle_observer = [](void* context, bool after) {
        auto& trace = *static_cast<Trace*>(context);
        if(trace.observer)
            trace.observer(trace.observer_context, after);
        if(!after)
            return;
        auto const& ram = trace.device.ab->core_state.cpu.data;
        uint8_t level = ram[0xa71];
        if(level != trace.previous) {
            trace.levels.push_back(level);
            trace.previous = level;
        }
        require(ram[0xa17] == 128 && ram[0xa72] == 255, "music fade changed master or SFX gain");
    };
    d.advance(BTN_RIGHT, 800000);
    // Let the battle entry finish while the longer audio fade is still running.
    d.advance(0, 4600000);
    require(d.battle_address() && d.ab->core_state.cpu.data[0xa73],
            "battle did not accept contact while music was fading");
    auto display = d.ab->peripherals.display.ram;
    d.tap(BTN_LEFT);
    require(d.ab->peripherals.display.ram != display,
            "music fade blocked input or display updates");
    d.tap(BTN_RIGHT); // Restore the menu selection or battle cursor.
    d.advance(0, 16000000);
    d.cycle_observer = trace.observer;
    d.observer_context = trace.observer_context;
    require(trace.levels.size() > 40 && trace.levels.back() == 255 &&
                d.ab->core_state.cpu.data[0xa73] == 0,
            "song switch did not complete its fade and restore the configured volume");
    for(unsigned i = 1; i + 1 < trace.levels.size(); ++i)
        require(trace.levels[i] < trace.levels[i - 1], "music fade did not ramp down");
}

// Telling Eliza that the rat is gone completes her quest: her potion opens the Supplies menu, and
// the quest's experience earns a level.
static void verify_quest_level_up(Device& d, fs::path const& out) {
    Game original = d.state();
    // She waits in Alden's home to hear of it.
    Game waiting = original;
    for(FLAG flag : {FLAG_RAT_ACCEPTED, FLAG_RAT_SIGHTED, FLAG_CLASSES_CHOSEN, FLAG_RAT_DEFEATED})
        waiting.flags.set_flag(flag);
    for(FLAG flag : {FLAG_RAT_REPORTED, FLAG_MENU_SUPPLIES})
        waiting.flags.clear_flag(flag);
    d.set_state(waiting);
    enter_house(d, positions::AldenDoor);
    d.frame();
    Game fixture = d.state();
    fixture.party.members[0].level = 1;
    fixture.party.members[0].experience = 8;
    fixture.party.members[0].perk_ranks = 0;
    d.set_state(fixture);
    face_npc(d, NPC_ELIZA);
    d.tap(BTN_A);
    require(d.prompt() != DIALOG_CLOSED, "Eliza did not answer");
    read_dialog(d);
    d.advance(0, 3200000);
    Snapshot rewarded = d.state();
    require(rewarded.get_flag(FLAG_RAT_REPORTED) && rewarded.gold == fixture.gold + 10 &&
                rewarded.party.members[0].level == 2 &&
                party_unspent_perks(rewarded.party.members[0]) == 1,
            "reporting the rat did not earn a level and a perk choice");
    // The panels show as soon as the reward is handed over, in the middle of the conversation.
    require(!rewarded.get_flag(FLAG_MENU_SUPPLIES), "Eliza went on before the quest panel");
    unsigned serial = d.serial();
    d.advance(0, 3200000);
    require(d.serial() == serial, "quest completion panel did not wait for dismissal");
    d.capture(out / "rat-quest-complete.pgm");
    d.tap(BTN_A);
    d.advance(0, 3200000);
    require(d.serial() == serial, "quest level-up notice did not wait for dismissal");
    d.capture(out / "quest-level-up.pgm");
    d.tap(BTN_A);
    d.advance(0, 3200000);
    require(d.prompt() != DIALOG_CLOSED, "Eliza did not go on after the quest panels");
    read_dialog(d);
    d.advance(0, 3200000);
    Snapshot const thanked = d.state();
    require(thanked.get_flag(FLAG_MENU_SUPPLIES) &&
                thanked.supplies.quantity[SUPPLY_POTION] ==
                    fixture.supplies.quantity[SUPPLY_POTION] + 1,
            "reporting the rat did not bring a potion and open the Supplies menu");
    serial = d.serial();
    d.frame();
    require(d.serial() != serial && party_unspent_perks(d.state().party.members[0]) == 1,
            "dismissing the quest notice did not resume exploration with a pending perk");
    leave_house(d, positions::AldenExit);
    d.set_state(original);
    d.advance(0, 1600000);
}

static void verify_equipment(Device& d, fs::path const& out) {
    Game fixture = d.state();
    for(uint8_t id = 0; id < ITEM_DEFINED_COUNT; ++id)
        require(!fixture.get_flag(equipment_flag(id)), "new game starts with owned equipment");
    fixture.flags.set_flag(equipment_flag(ITEM_FIRSTSTRIKE_SWORD));
    fixture.party.members[1] = {12, 4, MOVEMENT_STEP, ATTACK_SHOOT, NPC_ELIZA, 1, 0, 0, {}};
    fixture.party.count = 2;
    d.set_state(fixture);

    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_DOWN);
    d.tap(BTN_DOWN);
    d.tap(BTN_A); // Party
    d.advance(0, 8000000);
    d.tap(BTN_UP);
    d.tap(BTN_A); // Equipment
    d.tap(BTN_RIGHT); // The second member
    d.tap(BTN_A); // Weapon picker
    d.tap(BTN_DOWN); // Firststrike Sword
    d.tap(BTN_A); // Details
    d.capture(out / "equipment-details.pgm");
    d.tap(BTN_A); // Equip
    Game equipped = d.state();
    require(equipment_get(equipped.party.members[1], SLOT_WEAPON) == ITEM_FIRSTSTRIKE_SWORD,
            "Party did not equip Firststrike Sword");
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.tap(BTN_LEFT); // Traveler
    d.tap(BTN_A);
    d.tap(BTN_DOWN);
    d.capture(out / "equipment-picker-worn.pgm");
    d.tap(BTN_A);
    d.tap(BTN_A); // Transfer
    Game transferred = d.state();
    require(equipment_get(transferred.party.members[0], SLOT_WEAPON) == ITEM_FIRSTSTRIKE_SWORD &&
                equipment_get(transferred.party.members[1], SLOT_WEAPON) == ITEM_NONE,
            "Party did not transfer Firststrike Sword to the traveler");
    d.tap(BTN_B);
    d.tap(BTN_UP); // Unequip
    d.tap(BTN_A);
    Game unequipped = d.state();
    require(equipment_get(unequipped.party.members[0], SLOT_WEAPON) == ITEM_NONE &&
                unequipped.get_flag(equipment_flag(ITEM_FIRSTSTRIKE_SWORD)),
            "Party unequip did not preserve ownership");
    d.tap(BTN_DOWN);
    d.tap(BTN_A);
    d.tap(BTN_A); // Equip for the save/restart check.
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.advance(0, 8000000);
}

static void verify_supplies(Device& d, fs::path const& out) {
    Game original = d.state();
    require(std::ranges::all_of(original.supplies.quantity, [](uint8_t n) { return !n; }),
            "a new game has supplies");
    Game injured = original;
    injured.supplies = {{2, 1, 1, 1}};
    injured.party.members[0].hp = 1;
    d.set_state(injured);
    d.tap(BTN_B);
    unsigned serial = d.serial();
    for(unsigned i = 0; i < 3; ++i)
        d.tap(BTN_DOWN);
    d.tap(BTN_A);
    d.advance(0, 3200000);
    d.capture(out / "supplies-list.pgm");
    d.tap(BTN_A);
    d.capture(out / "supplies-details.pgm");
    d.tap(BTN_A);
    d.capture(out / "supplies-target.pgm");
    d.advance(BTN_A, 3200000);
    require(d.state().party.members[0].hp == 9 &&
                d.state().supplies.quantity[SUPPLY_POTION] == 1,
            "Potion target or held-A handling is incorrect");
    d.advance(0);
    d.tap(BTN_DOWN);
    d.tap(BTN_A);
    d.tap(BTN_A);
    d.capture(out / "supplies-confirm.pgm");
    d.tap(BTN_B);
    require(d.state().party.members[0].hp == 9 &&
                d.state().supplies.quantity[SUPPLY_ELIXIR] == 1,
            "cancelled Elixir changed the party or inventory");
    d.tap(BTN_A);
    d.tap(BTN_A);
    require(d.state().party.members[0].hp == PARTY_BASE_HP &&
                !d.state().supplies.quantity[SUPPLY_ELIXIR],
            "confirmed Elixir did not heal the party");
    require(d.serial() == serial, "Supplies advanced exploration");
    d.tap(BTN_B);
    d.frame();
    require(d.serial() != serial, "Supplies did not resume exploration");
    original.supplies = d.state().supplies;
    d.set_state(original);
}

// The drinks lift current HP and AP above the maximum. The list holds six rows once both are
// carried, and scrolls to the last two, which the Potion's four rows did not need.
static void verify_drinks(Device& d, fs::path const& out) {
    Game original = d.state();
    Game carrying = original;
    carrying.supplies = {{2, 1, 1, 1, 2, 2}};
    PartyMember& alden = carrying.party.members[0];
    alden.hp = party_max_hp(alden);
    alden.ap = party_max_ap(alden);
    d.set_state(carrying);
    d.tap(BTN_B);
    unsigned serial = d.serial();
    for(unsigned i = 0; i < 3; ++i)
        d.tap(BTN_DOWN);
    d.tap(BTN_A);
    d.advance(0, 3200000);
    d.capture(out / "drinks-list-top.pgm");
    for(unsigned i = 0; i < SUPPLY_CLEARBELL; ++i)
        d.tap(BTN_DOWN);
    d.capture(out / "drinks-list.pgm");
    d.tap(BTN_A);
    d.capture(out / "drinks-details.pgm");
    d.tap(BTN_A);
    d.capture(out / "drinks-target.pgm");
    d.advance(BTN_A, 3200000);
    d.advance(0);
    require(d.state().party.members[0].ap == party_max_ap(alden) + 1 &&
                d.state().supplies.quantity[SUPPLY_CLEARBELL] == 1 &&
                d.state().party.members[0].hp == party_max_hp(alden),
            "Clearbell Tea did not add one AP above the maximum");
    d.tap(BTN_UP);
    d.tap(BTN_A);
    d.tap(BTN_A);
    d.capture(out / "drinks-draught-target.pgm");
    d.advance(BTN_A, 3200000);
    d.advance(0);
    require(d.state().party.members[0].hp == party_hp_ceiling(alden) &&
                d.state().supplies.quantity[SUPPLY_FORTIFYING] == 1,
            "the Fortifying Draught did not add three HP above the maximum");
    // At the ceiling, nobody can drink another: the list says so, and nothing is spent.
    d.tap(BTN_A);
    d.tap(BTN_A);
    require(d.state().supplies.quantity[SUPPLY_FORTIFYING] == 1 &&
                d.state().party.members[0].hp == party_hp_ceiling(alden),
            "a draught was drunk at the ceiling");
    d.capture(out / "drinks-limit.pgm");
    require(d.serial() == serial, "Supplies advanced exploration");
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.frame();
    require(d.serial() != serial, "Supplies did not resume exploration");
    d.set_state(original);
}

static void enter_exploration_with_fade(Device& d, uint8_t button) {
    auto serial = d.serial();
    FadeTrace trace(d);
    d.advance(button, (FADE_STEPS + 2) * 320000);
    require(d.serial() == serial, "exploration advanced during the title transition");
    d.frame();

    auto lit_pixels = [](FadeTrace::Frame const& frame) {
        return std::accumulate(frame.pixels.begin(), frame.pixels.end(), 0,
                               [](int total, uint8_t pixels) { return total + std::popcount(pixels); });
    };
    auto black = std::find_if(trace.frames.begin() + 1, trace.frames.end(),
                              [&](FadeTrace::Frame const& frame) { return !lit_pixels(frame); });
    require(black - trace.frames.begin() >= 3 && trace.frames.end() - black > 3,
            "the title transition did not present black between the scenes");
    require(lit_pixels(*(black - 3)) > lit_pixels(*(black - 1)) &&
                lit_pixels(*(black + 1)) < lit_pixels(*(black + 3)),
            "the title transition did not fade out and back in");
}

// A new game leaves the title through black into the opening cutscene, which fades in.
static void enter_opening_with_fade(Device& d, uint8_t button) {
    auto serial = d.serial();
    FadeTrace trace(d);
    d.advance(button, 32000000);
    require(d.serial() == serial && d.state().area == AREA_RITUAL,
            "a new game did not open with its cutscene");

    auto lit_pixels = [](FadeTrace::Frame const& frame) {
        return std::accumulate(frame.pixels.begin(), frame.pixels.end(), 0,
                               [](int total, uint8_t pixels) { return total + std::popcount(pixels); });
    };
    auto black = std::find_if(trace.frames.begin() + 1, trace.frames.end(),
                              [&](FadeTrace::Frame const& frame) { return !lit_pixels(frame); });
    require(black - trace.frames.begin() >= 3 && trace.frames.end() - black > 3,
            "the title did not fade to black before the cutscene");
    require(lit_pixels(*(black - 3)) > lit_pixels(*(black - 1)) &&
                lit_pixels(trace.frames.back()) > lit_pixels(*(black - 1)),
            "the title did not fade out and the cutscene in");
}

// The pre-title and title with their audio, then a new game through its opening cutscene, every
// frame of which is held to the budget, and into exploration.
static void verify_boot(Device& d, fs::path const& out) {
    d.advance(0, 3200000);
    require(d.serial() == 0 && !d.state().options.disabled && !d.music_enabled(),
            "audio started before the title");
    d.capture(out / "pre-title.pgm");
    d.tap(BTN_B);
    require(d.state().options.disabled && !d.music_enabled(), "B did not mute from pre-title");
    d.capture(out / "pre-title-muted.pgm");
    d.tap(BTN_B);
    require(!d.state().options.disabled && !d.music_enabled(),
            "choosing enabled audio started playback before the title");
    d.advance(BTN_A, 2500000);
    require(!d.music_enabled(), "music started while the logo was moving");
    d.capture(out / "pre-title-moving.pgm");
    d.advance(BTN_A, 4000000);
    require(!d.music_enabled(), "music started while the title scene was fading in");
    d.capture(out / "pre-title-fade-in.pgm");
    d.advance(BTN_A, 6300000);
    require(d.serial() == 0 && d.music_enabled(), "held A skipped the animated title");
    d.advance(0);
    d.capture(out / "title.pgm");
    unsigned title_song = audio_pointer(d, AUDIO_MUSIC_START);
    enter_opening_with_fade(d, BTN_A);
    unsigned opening_song = settled_song(d);
    require(opening_song != title_song, "the cutscene kept the title song");
    watch_opening(d, out / "opening");
    read_dialog(d);
    require(settled_song(d) != opening_song, "exploration kept the cutscene's song");
    d.frame();
    require(d.serial() != 0 && d.state().ticks != 0 && d.state().area == AREA_OUTDOOR,
            "the opening did not give way to exploration");
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"boot, audio and the opening\"}\n";
}

static void verify_opening_skip(Device& d, fs::path const& out) {
    d.open_title();
    enter_opening_with_fade(d, BTN_A);
    d.measure_frames();

    d.advance(BTN_B, 3200000);
    require(d.state().area == AREA_RITUAL && d.prompt() == DIALOG_CLOSED,
            "holding the first B press skipped the scene");
    d.capture(out / "opening-skip.pgm", true);
    d.advance(0, 48000000);
    d.capture(out / "opening-skip-expired.pgm", true);
    d.tap(BTN_B);
    require(d.state().area == AREA_RITUAL && d.prompt() == DIALOG_CLOSED,
            "B skipped after the prompt expired");

    // B fills the page during typing. Either button during the guard must leave it in place.
    uint64_t const deadline = d.ab->core_state.cpu.cycle_count + 160000000;
    while(d.prompt() == DIALOG_CLOSED) {
        d.advance(0, 320000);
        require(d.ab->core_state.cpu.cycle_count < deadline, "opening dialog did not start");
    }
    require(d.prompt() == DIALOG_TYPING, "opening dialog did not type its text");
    d.advance(0, 3200000); // Allow the panel to slide in before pressing during typing.
    require(d.prompt() == DIALOG_TYPING, "opening dialog typed out before the B press");
    d.advance(BTN_B, 3200000);
    require(d.prompt() == DIALOG_DONE, "B did not fill the current page");
    d.tap(BTN_A);
    d.tap(BTN_B);
    require(d.prompt() == DIALOG_DONE, "a mistimed press advanced the text page");
    d.wait_for_prompt();
    d.advance(0, 48000000); // Give the skip prompt time to expire during dialog.
    d.tap(BTN_B);
    require(d.prompt() == DIALOG_CLOSED && d.state().area == AREA_RITUAL,
            "B did not advance dialog and leave the scene playing");
    d.advance(0, 4800000); // Let the panel close and the camera get under way.
    d.tap(BTN_B);
    require(d.state().area == AREA_RITUAL && d.prompt() == DIALOG_CLOSED,
            "B skipped after the prompt expired during dialog");

    d.advance(BTN_B, 16000000);
    Snapshot after = d.state();
    require(after.area == AREA_OUTDOOR && after.get_flag(FLAG_INTRO_SHOWN) &&
                after.player.x == positions::PlayerStart.x * TILE &&
                after.player.y == positions::PlayerStart.y * TILE,
            "a fresh B press did not skip to the normal exploration start");
    d.advance(0, 1600000);
    require(d.prompt() == DIALOG_TYPING, "the skip press affected the waking dialog");
    report_frames("opening_skip", d);
}

static void verify_dialog_answer_guard(Device& d) {
    read_dialog(d);
    skip_story(d);
    enter_house(d, positions::InnDoor);
    TilePos const counter = positions::InnCounterRegion.tile_at(1, 0);
    place_player(d, {counter.area, counter.x, (uint8_t)(counter.y + 1)}, NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    d.wait_for_prompt();
    require(d.prompt() == DIALOG_DONE, "the innkeeper did not give his greeting");
    d.tap(BTN_A);
    require(d.prompt() == DIALOG_TYPING, "the innkeeper did not start typing the offer");

    d.advance(BTN_B, 3200000);
    require(d.prompt() == DIALOG_CHOICE, "B did not finish typing the yes/no question");
    d.tap(BTN_B);
    d.tap(BTN_A);
    require(d.prompt() == DIALOG_CHOICE, "a mistimed press answered the yes/no question");
    d.wait_for_prompt();
    d.tap(BTN_B);
    require(d.prompt() == DIALOG_TYPING && !d.state().get_flag(FLAG_INN_ROOM_RESERVED),
            "B did not decline the offer after the guard");
}

// Movement, supplies, a level, a perk and equipment, then a save and a restart.
// The laser vault, the dungeon's costliest scene: the last turn that lights the crystal, then a
// walk through the room with the longest beam in view. The native tests cover its rules.
static void verify_laser_vault(Device& d, fs::path const& out) {
    d.frame();
    Game g = d.state();
    g.area = AREA_LASER_VAULT;
    g.dimensions = {LASER_VAULT_WIDTH, LASER_VAULT_HEIGHT};
    // Beside the first mirror, with the second and fourth already turned.
    g.player = {(uint16_t)((positions::LaserVaultMirrorA.x + 1) * TILE),
                (uint16_t)(positions::LaserVaultMirrorA.y * TILE), WEST, 0};
    memset(&g.npcs, 0, sizeof(g.npcs));
    g.npcs.entering = 1;
    g.transient_bits.write_bits(0, 4, 0b1010);
    d.set_state(g);
    d.prepare_next = true;
    d.frame();
    d.measure_frames();
    d.tap(BTN_A);
    d.advance(0, 1600000);
    require(d.state().get_flag(FLAG_LASER_VAULT_SOLVED), "the last turn did not light the crystal");
    d.capture(out / "laser-vault.pgm");
    summary("laser_vault_north", d, 40, BTN_UP);
    summary("laser_vault_east", d, 96, BTN_RIGHT);
    summary("laser_vault_south", d, 32, BTN_DOWN);
    summary("laser_vault_west", d, 64, BTN_LEFT);
    d.capture(out / "laser-vault-walked.pgm");
}

static void verify_smoke(Device& d, fs::path const& package, fs::path const& out) {
    d.open_title();
    start_new_game(d);
    skip_story(d);
    auto initial = d.state();
    d.hold(BTN_DOWN, 4);
    require(d.state().player.y > initial.player.y, "smoke movement failed");
    d.capture(out / "exploration.pgm");
    verify_area_music(d);
    verify_jukebox(d, out);
    verify_supplies(d, out);
    verify_drinks(d, out);
    verify_quest_level_up(d, out);
    verify_perk_choice(d, out);
    verify_equipment(d, out);
    verify_map_marker(d, out);
    d.tap(BTN_B);
    unsigned serial = d.serial();
    d.advance(0, 800000);
    require(d.serial() == serial, "smoke menu did not pause exploration");
    d.tap(BTN_DOWN); // Save, immediately below Resume.
    d.capture(out / "pause-top.pgm");
    d.advance(BTN_A, 6400000);
    require(d.serial() == serial && confirmation_visible(d),
            "Save did not keep the game paused with an acknowledgment panel");
    d.capture(out / "game-saved.pgm");
    auto saved = d.state();
    auto sector = d.sector();
    constexpr uint16_t START_CHUNK = explore_chunk_index(
        positions::PlayerStart.x / EXPLORE_CHUNK_WIDTH, positions::PlayerStart.y / EXPLORE_CHUNK_HEIGHT);
    require(saved.explored.get_flag(START_CHUNK), "smoke save missed the starting chunk");
    require((sector[0] | (uint16_t)sector[1] << 8) == sizeof(Game) &&
                sector[2] == SAVE_VERSION && !memcmp(sector.data() + 2, &saved, sizeof(Game)),
            "smoke save did not persist the live game");

    d.tap(BTN_A); // Close the acknowledgment.
    d.frame();
    require(d.serial() != serial, "closing the save panel did not resume exploration");
    d.tap(BTN_B);
    d.tap(BTN_UP); // Wrap to New Game and reveal the final row.
    d.capture(out / "pause-scrolled.pgm");
    verify_new_game_from_menu(d, sector);

    Device restarted(package, d.game_addr, d.marker_addr, d.serial_addr, d.dialog_addr);
    restarted.phase_addr = d.phase_addr;
    restarted.import_sector(sector);
    restarted.open_title();
    restarted.tap(BTN_A);
    restarted.frame();
    auto loaded = restarted.state();
    require(restarted.serial() != 0 && loaded.area == saved.area && loaded.gold == saved.gold &&
                loaded.player.x == saved.player.x && loaded.player.y == saved.player.y,
            "smoke restart did not restore the save");
    require(!memcmp(&loaded.explored, &saved.explored, sizeof(ExploredChunks)),
            "smoke restart lost outdoor discoveries");
    require(loaded.supplies.quantity[SUPPLY_POTION] == 1 &&
                loaded.supplies.quantity[SUPPLY_ELIXIR] == 0,
            "smoke restart did not restore used supplies");
    PartyMember const& member = loaded.party.members[0];
    require(loaded.get_flag(equipment_flag(ITEM_FIRSTSTRIKE_SWORD)) &&
                equipment_get(member, SLOT_WEAPON) == ITEM_FIRSTSTRIKE_SWORD &&
                equipment_get(loaded.party.members[1], SLOT_WEAPON) == ITEM_NONE,
            "smoke restart did not restore equipment ownership and slots");
    require(party_movement_perk_rank(member) == 1 && member.hp == 8 && party_max_hp(member) == 12 &&
                party_unspent_perks(member) == 0,
            "smoke restart did not restore the learned perk and current HP");

    sector[2] ^= 0x40; // Another Game layout version; saves carry no checksum.
    Device corrupt(package, d.game_addr, d.marker_addr, d.serial_addr, d.dialog_addr);
    corrupt.phase_addr = d.phase_addr;
    corrupt.import_sector(sector);
    corrupt.open_title();
    require(corrupt.state().gold == 0, "startup accepted an invalid save");
    start_new_game(corrupt); // The title starts a new game instead of continuing.
    skip_story(corrupt);
    verify_laser_vault(corrupt, out);

    std::cout << "{\"result\":\"PASS\",\"scenario\":\"input, display, perk confirmation, "
                 "save/restart, invalid save rejection and the laser vault\"}\n";
}

// Measures the last of the way east, which casts the boulders, and pushes the gate open. The
// content test proves this order of pushes, and that no order traps.
static void open_boulder_gate(Device& d, fs::path const& out) {
    summary("approach_gate_east", d, 56, BTN_RIGHT);
    constexpr NPC_ID BOULDERS[] = {NPC_BOULDER_A, NPC_BOULDER_B, NPC_BOULDER_C, NPC_BOULDER_D};
    for(NPC_ID id : BOULDERS)
        require(find_actor(d, id).id == id, "walking up to the gate did not cast every boulder");
    d.capture(out / "07-gate.pgm", true);

    // Four pushes open the gate. The content test proves this order, and that no order traps.
    struct Push {
        NPC_ID boulder;
        TilePos from;
        DIRECTION facing;
        TilePos to;
    };

    constexpr TilePos a = positions::BoulderA, b = positions::BoulderB, c = positions::BoulderC;
    constexpr Push PUSHES[] = {
        {NPC_BOULDER_B,
         {b.area, b.x, (uint8_t)(b.y + 1)},
         NORTH,
         {b.area, b.x, (uint8_t)(b.y - 1)}},
        {NPC_BOULDER_C, {c.area, (uint8_t)(c.x - 1), c.y}, EAST, {c.area, (uint8_t)(c.x + 1), c.y}},
        {NPC_BOULDER_C, c, EAST, {c.area, (uint8_t)(c.x + 2), c.y}},
        {NPC_BOULDER_A,
         {a.area, a.x, (uint8_t)(a.y + 1)},
         NORTH,
         {a.area, a.x, (uint8_t)(a.y - 1)}},
    };
    unsigned index = 0;
    for(Push const& push : PUSHES) {
        place_player(d, push.from, push.facing);
        d.frame();
        require(d.state().can_interact, "a boulder of the solution could not be reached");
        d.tap(BTN_A);
        d.advance(0, 8000000);
        Npc boulder = find_actor(d, push.boulder);
        require(boulder.id == push.boulder && boulder.actor.x == push.to.x * TILE &&
                    boulder.actor.y == push.to.y * TILE,
                "a boulder of the solution did not roll");
        d.capture(out / ("08-push-" + std::to_string(++index) + ".pgm"), true);
    }
}

// On past the open gate, then far enough that its boulders unload, and back to cast them again.
static void pass_boulder_gate(Device& d, fs::path const& out) {
    constexpr NPC_ID BOULDERS[] = {NPC_BOULDER_A, NPC_BOULDER_B, NPC_BOULDER_C, NPC_BOULDER_D};
    place_player(d, positions::ClearingExit, EAST);
    d.frame();
    require(d.state().flags.get_flag(FLAG_LEFT_CLEARING), "leaving the clearing went unnoticed");
    summary("village_gate", d, 30);
    d.capture(out / "09-past-the-gate.pgm", true);

    // Far from their chunk the boulders unload; walking back casts them at their sites again.
    place_player(d,
                 {AREA_OUTDOOR, (uint8_t)(positions::ClearingExit.x + 8),
                  (uint8_t)(positions::ClearingExit.y + 1)},
                 WEST);
    d.frame();
    for(NPC_ID id : BOULDERS)
        require(find_actor(d, id).id == NPC_NONE, "a boulder outlived its chunk");
    summary("approach_gate_west", d, 112, BTN_LEFT);
    for(NPC_ID id : BOULDERS)
        require(find_actor(d, id).id == id, "walking back did not cast every boulder");
    require(find_actor(d, NPC_BOULDER_A).actor.y == positions::BoulderA.y * TILE &&
                find_actor(d, NPC_BOULDER_C).actor.x == positions::BoulderC.x * TILE,
            "an unloaded boulder did not return to its site");
}

// Walking into slanted terrain searches for a corner to slide past on every frame. These walks
// along slopes around the gate once overran the budget.
static void walk_gate_slopes(Device& d) {
    struct Walk {
        char const* name;
        int16_t x, y; // Pixels from the gate's mouth.
        uint8_t held;
        unsigned frames;
    };

    constexpr Walk WALKS[] = {{"gate_slope_east", -12, -14, BTN_RIGHT, 6},
                              {"gate_slope_south", 132, 32, BTN_DOWN, 8},
                              {"gate_slope_north", -9, -8, BTN_UP, 4}};
    for(Walk const& walk : WALKS) {
        place_player(d, (uint16_t)(positions::GateMouth.x * TILE + walk.x),
                     (uint16_t)(positions::GateMouth.y * TILE + walk.y), EAST);
        summary(walk.name, d, walk.frames, walk.held);
    }
}

// The exploration frames that run closest to the budget: the boulder gate, walked from the west,
// pushed open, passed and approached again, and the slopes around it.
static void verify_gate(Device& d, fs::path const& out) {
    // The story's state on this walk: Go Home is tracked, so its arrow is drawn, and the boulders
    // have been remarked on.
    Game walking = d.state();
    for(FLAG flag : {FLAG_HOME_STARTED, FLAG_MENU_JOURNAL, FLAG_BOULDERS_NOTICED})
        walking.flags.set_flag(flag);
    walking.selected_quest = QUEST_GO_HOME;
    d.set_state(walking);

    place_player(d,
                 {AREA_OUTDOOR, (uint8_t)(positions::GateMouth.x - 8),
                  (uint8_t)(positions::GateMouth.y + 1)},
                 EAST);
    uint16_t const sight = positions::BoulderSightRegion.origin.x;
    for(unsigned frames = 0; (d.state().player.x + FOOT_CENTER_X) >> TILE_SHIFT < sight; ++frames) {
        require(frames < 200, "the walk to the gate stalled");
        d.frame(BTN_RIGHT);
    }
    open_boulder_gate(d, out);
    pass_boulder_gate(d, out);
    walk_gate_slopes(d);
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"the boulder gate\"}\n";
}

// The transitions that run closest to the frame budget: entering and leaving a house, opening and
// closing the pause menu, loading a save and opening the Journal.
static void verify_transitions(Device& d) {
    verify_house_fades(d);
    {
        Interaction timing(d);
        d.advance(0, 800000);
        d.tap(BTN_B);
        d.advance(0, 3200000);
        timing.verify("pause_open");
    }
    d.tap(BTN_DOWN); // Save
    d.tap(BTN_A);
    {
        Interaction timing(d);
        d.tap(BTN_B);
        d.frame();
        timing.verify("save_panel_close");
    }
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Load
    {
        Interaction timing(d);
        d.tap(BTN_A);
        d.frame();
        timing.verify("pause_load");
    }
    d.tap(BTN_B);
    d.advance(0, 1600000);
    for(unsigned row = 0; row < PAUSE_JOURNAL - PAUSE_RESUME; ++row)
        d.tap(BTN_DOWN);
    {
        Interaction timing(d);
        auto& cpu = d.ab->core_state.cpu;
        // Match the Ardens GUI's RAM-bounds check while drawing the populated Journal.
        cpu.autobreaks.reset(absim::AB_OOB_DEREF);
        cpu.enabled_autobreaks.set(absim::AB_OOB_DEREF);
        d.tap(BTN_A);
        d.advance(0, 3200000);
        cpu.enabled_autobreaks.reset(absim::AB_OOB_DEREF);
        timing.verify("journal_open");
    }
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"transitions near the frame budget\"}\n";
}

static void verify_runic_cave(Device& d, fs::path const& out) {
    TilePos mouth = positions::RunicCaveEntrance;
    place_player(d, {mouth.area, mouth.x, (uint8_t)(mouth.y + 1)}, NORTH);
    for(uint8_t i = 0; i <= TILE && d.state().area != AREA_RUNIC_CAVE; ++i)
        d.frame(BTN_UP);
    require(d.state().area == AREA_RUNIC_CAVE, "the runic passage did not enter");

    // Face the east end of the three-part block from above, then walk east during the slide.
    TilePos block = positions::RunicCaveBlockF;
    TilePos stance{block.area, (uint8_t)(block.x + 2), (uint8_t)(block.y - 1)};
    place_player(d, stance, SOUTH);
    require(d.state().can_interact, "the runic end did not become interactive");
    d.capture(out / "runic-cave-before.pgm");
    d.measure_frames();
    d.frame(BTN_A);
    for(uint8_t i = 0; i < TILE / 2; ++i)
        d.frame(BTN_RIGHT);
    Snapshot moving = d.state();
    require(moving.npcs.actors[0].id >= NPC_MANUAL_FIRST &&
                moving.npcs.actors[2].id >= NPC_MANUAL_FIRST &&
                moving.player.x > stance.x * TILE,
            "the three-part slide did not let the player walk");
    d.capture(out / "runic-cave-moving.pgm");
    for(uint8_t i = 0; i <= TILE / 2; ++i)
        d.frame();
    require(!d.state().npcs.actors[0].id &&
                d.cached_tile(block.x + 3, block.y) == CAVE_TILE_SARCOPHAGUS_EAST,
            "the three-part slide did not return to terrain");
    d.capture(out / "runic-cave-after.pgm");
    report_frames("runic_cave_horizontal_slide", d);

    using namespace handler_impl::runic_cave;
    auto set_arrangement = [&d](int8_t const (&offsets)[BOARD.count], bool before_final = false) {
        auto g = d.state();
        g.transient_bits.reset();
        for(uint8_t i = 0; i < BOARD.count; ++i) {
            auto const& definition = DEFINITIONS[i];
            uint8_t initial = definition.initial_axis() - definition.minimum;
            uint8_t at = (uint8_t)(initial + offsets[i] - (before_final && i == ROYAL));
            g.transient_bits.write_bits(BOARD.first_bit + i * BOARD.position_bits,
                                        BOARD.position_bits, initial ^ at);
        }
        d.set_state(g);
    };

    // Set up the first southward move of B after E leaves its lane. The player can push
    // from the north while the entering cell is a row past the bottom of the cache.
    constexpr int8_t BEFORE_B_PUSH[] = {0, 0, 0, -3, -3, 0, -1, 0, 0};
    set_arrangement(BEFORE_B_PUSH);
    block = positions::RunicCaveBlockB;
    place_player(d, {block.area, block.x, (uint8_t)(block.y - 1)}, SOUTH);
    require(d.state().can_interact, "the vertical runic end did not become interactive");
    require(block.y + 3 >= d.state().view.cache.origin_ty + CACHE_HEIGHT,
            "the push destination was inside the cache");
    d.measure_frames();
    d.frame(BTN_A);
    for(uint8_t i = 0; i <= TILE; ++i)
        d.frame(i < TILE / 2 ? BTN_RIGHT : 0);
    require(!d.state().npcs.actors[0].id, "the vertical slide did not retire");
    report_frames("runic_cave_vertical_slide", d);
    place_player(d, block, SOUTH);
    require(d.cached_tile(block.x, block.y + 3) == CAVE_TILE_SARCOPHAGUS_SOUTH,
            "the vertical slide did not return to terrain");

    // Measure the final slide, where committing blocks and opening the gate share a frame.
    set_arrangement(SOLVED_OFFSETS, true);
    TilePos target = positions::RunicCaveTargetRegion.origin;
    place_player(d, {target.area, (uint8_t)(target.x - 2), target.y}, EAST);
    d.measure_frames();
    d.frame(BTN_A);
    for(uint8_t i = 0; i <= TILE; ++i)
        d.frame();
    require(d.state().get_flag(FLAG_RUNIC_CAVE_SOLVED), "the final runic slide did not solve");
    report_frames("runic_cave_final_slide", d);
}

static void add_companions(Device& d) {
    Game party = d.state();
    party.party.members[1] = {12, 4, MOVEMENT_CHARGE, ATTACK_REACH, NPC_GARRICK, 1, 0, 0, {}};
    party.party.members[2] = {12, 4, MOVEMENT_STEP, ATTACK_STRIKE, NPC_ELIZA, 1, 0, 0, {}};
    party.party.members[3] = {12, 4, MOVEMENT_VAULT, ATTACK_IMPACT, NPC_BRENNA, 1, 0, 0, {}};
    party.party.count = PARTY_CAPACITY;
    d.set_state(party);
}

static void verify_companions(Device& d) {
    // Fill all three follower slots, then use the actual passage to put them in the cave.
    add_companions(d);
    TilePos const entrance = positions::CrystalCaveEntrance;
    place_player(d, {entrance.area, entrance.x, (uint8_t)(entrance.y + 1)}, NORTH);
    for(uint8_t frame = 0; frame <= TILE && d.state().area != AREA_CRYSTAL_CAVE; ++frame)
        d.frame(BTN_UP);
    require(d.state().area == AREA_CRYSTAL_CAVE, "the party did not enter the crystal cave");
    if(auto const* path = std::getenv("RPG_COMPANION_REPLAY")) {
        std::ifstream replay(path, std::ios::binary);
        int const start = replay.get();
        require(start != EOF, "missing crystal cave replay clock");
        Game g = d.state();
        require(g.player.x == positions::CrystalCaveExit.x * TILE &&
                    g.player.y == (positions::CrystalCaveExit.y - 1) * TILE,
                "the player did not start at the crystal cave arrival");
        d.finish_current_frame();
        g.ticks = (uint16_t)start;
        d.set_state(g);
        d.measure_frames();
        unsigned frames = 0;
        for(int key; (key = replay.get()) != EOF; ++frames)
            d.frame((uint8_t)key);
        d.finish_current_frame();
        Game const end = d.state();
        require(end.area == AREA_CRYSTAL_CAVE && !d.prompt() &&
                    end.ticks == (uint16_t)(start + frames) &&
                    std::abs((int)end.player.x - g.player.x) <= TILE / 4 &&
                    std::abs((int)end.player.y - g.player.y) <= TILE / 4,
                "the companion replay did not return to the cave entrance");
        report_frames("crystal_cave_with_three_companions", d);
        return;
    }
    d.measure_frames();
    for(uint8_t frame = 0; frame < TILE; ++frame)
        d.frame(BTN_UP);
    for(uint8_t frame = 0; frame < 5 * TILE; ++frame)
        d.frame(BTN_RIGHT);
    // Hold still long enough for the group to attempt an idle reposition.
    for(uint8_t frame = 0; frame < 9 * TILE; ++frame)
        d.frame();
    require(d.state().party.count == PARTY_CAPACITY, "exploration changed the party roster");
    report_frames("exploration_with_three_companions", d);

    // Return outdoors through a passage so catch-up runs with ordinary villagers in the cache.
    TilePos const exit = positions::CrystalCaveExit;
    place_player(d, {exit.area, exit.x, (uint8_t)(exit.y - 1)}, SOUTH);
    for(uint8_t frame = 0; frame <= TILE && d.state().area == AREA_CRYSTAL_CAVE; ++frame)
        d.frame(BTN_DOWN);
    require(d.state().area == AREA_OUTDOOR, "the party did not leave the crystal cave");
    enter_house(d, positions::AldenDoor);
    leave_house(d, positions::AldenExit);
    summary("village_with_three_companions_east", d, 7 * TILE, BTN_RIGHT);
    summary("village_with_three_companions_south", d, 4 * TILE, BTN_DOWN);
    summary("village_with_three_companions_idle", d, 9 * TILE);

    enter_house(d, positions::ShopDoor);
    leave_house(d, positions::ShopExit);
    summary("market_with_three_companions_south", d, 4 * TILE, BTN_DOWN);
    summary("market_with_three_companions_west", d, 5 * TILE, BTN_LEFT);

    // Stonehaven's smith and veteran each have a room of their own, which the whole party shares.
    enter_house(d, positions::SmithyDoor, AREA_STONEHAVEN_INTERIORS);
    require(find_actor(d, NPC_ULF).id == NPC_ULF, "Ulf was not at his forge");
    summary("smithy_with_three_companions", d, 3 * TILE, BTN_UP);
    leave_house(d, positions::SmithyExit);
    enter_house(d, positions::VeteranDoor, AREA_STONEHAVEN_INTERIORS);
    require(find_actor(d, NPC_VOSS).id == NPC_VOSS, "Voss was not in his rooms");
    summary("veteran_room_with_three_companions", d, 3 * TILE, BTN_UP);
    leave_house(d, positions::VeteranExit);
    enter_house(d, positions::ArchiveDoor, AREA_STONEHAVEN_INTERIORS);
    require(find_actor(d, NPC_EDDA).id == NPC_EDDA, "Edda was not in the Archive");
    summary("archive_with_three_companions", d, 3 * TILE, BTN_UP);
    leave_house(d, positions::ArchiveExit);

    // The cooper, the apothecary and the scholar each have a room of their own as well.
    enter_house(d, positions::ApothecaryDoor, AREA_STONEHAVEN_INTERIORS);
    require(find_actor(d, NPC_ALYS).id == NPC_ALYS, "Alys was not behind her counter");
    summary("apothecary_with_three_companions", d, 3 * TILE, BTN_UP);
    leave_house(d, positions::ApothecaryExit);
    // Nim and Orrin stand beyond the first view of their rooms, and are cast as the party walks in.
    enter_house(d, positions::CooperDoor, AREA_STONEHAVEN_INTERIORS);
    summary("cooperage_with_three_companions", d, 3 * TILE, BTN_UP);
    require(find_actor(d, NPC_NIM).id == NPC_NIM, "Nim was not in the cooperage");
    leave_house(d, positions::CooperExit);
    enter_house(d, positions::ScholarDoor, AREA_STONEHAVEN_INTERIORS);
    summary("study_with_three_companions", d, 3 * TILE, BTN_UP);
    require(find_actor(d, NPC_ORRIN).id == NPC_ORRIN, "Orrin was not in the study");
    leave_house(d, positions::ScholarExit);

    // Stonehaven's townspeople each wander a short stretch of a street. The worst places are where
    // two of them share the view with the whole party: the road in from the gate, the market street
    // and the bank. The abbey scenes after them also show that none stays in the pool once the
    // traveler has gone on.
    struct Street {
        char const* name;
        TilePos from;
        NPC_ID first, second;
        unsigned tiles;
    };

    static constexpr Street STREETS[] = {
        {"stonehaven_gate_road", {1, 76, 89}, NPC_JOSS, NPC_HESPER, 8},
        {"stonehaven_market", {1, 90, 103}, NPC_LOWEN, NPC_PELL, 12},
        {"stonehaven_bank", {1, 113, 95}, NPC_DARA, NPC_CORIN, 8},
    };
    for(auto const& street : STREETS) {
        place_player(d, street.from, EAST);
        d.advance(0, 48000000); // The companions catch up.
        require(d.state().area == street.from.area, "the street is not outdoors");
        require(d.ab->core_state.cpu.data[AUDIO_MUSIC_LOOP],
                "the street does not loop Stonehaven's song");
        require(find_actor(d, street.first).id == street.first ||
                    find_actor(d, street.second).id == street.second,
                "no townsperson is in view of the street");
        summary((std::string(street.name) + "_with_three_companions").c_str(), d,
                street.tiles * TILE, BTN_RIGHT);
    }

    // A mark asks for its scene when the traveler steps onto it, from a handler in the chunk of
    // open meadow that it lies in, and the quest has put the creatures beside it.
    Game papered = d.state();
    papered.flags.set_flag(FLAG_RUBBINGS_STARTED);
    d.set_state(papered);
    place_player(d,
                 {positions::EastMark.area, (uint8_t)(positions::EastMark.x - 4),
                  (uint8_t)(positions::EastMark.y + 2)},
                 EAST);
    d.advance(0, 48000000); // The companions catch up.
    summary("mark_meadow_with_three_companions", d, 8 * TILE, BTN_RIGHT);

    // The abbey's court is among the busiest open ground: its fountain, its buildings and the
    // brothers around them share the view with the whole party.
    constexpr TilePos fountain_watcher = positions::PerrinCourt;
    place_player(d,
                 {fountain_watcher.area, (uint8_t)(fountain_watcher.x + 3),
                  (uint8_t)(fountain_watcher.y - 2)},
                 WEST);
    d.advance(0, 48000000); // The companions catch up.
    require(find_actor(d, NPC_PERRIN).id == NPC_PERRIN, "the abbey's court is empty");
    summary("abbey_court_with_three_companions", d, 12 * TILE, BTN_LEFT);

    // The refectory is the busiest of the abbey's rooms: the party files through the passage to
    // the kitchen with two brothers in view.
    constexpr TilePos door = positions::RefectoryDoor, way_out = positions::RefectoryExit;
    place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    d.advance(0, 48000000);
    require(d.state().area == way_out.area, "the refectory door did not lead inside");
    place_player(d, {way_out.area, (uint8_t)(way_out.x + 1), (uint8_t)(way_out.y - 2)}, EAST);
    d.advance(0, 48000000);
    summary("abbey_refectory_with_three_companions", d, 6 * TILE, BTN_RIGHT);
}

// The wilderness (docs/game_logic.md, 6.3): walks past the groups that share a view with the whole
// party, along the roads and lawns where the patrols, wanderers and hunters stand closest together.
// Each walk stops short of the creatures' reach, because a fight would end it.
static void verify_wilderness_frames(Device& d) {
    add_companions(d);
    Game travel = d.state();
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_STONE_GUARDIAN_DEFEATED})
        travel.flags.set_flag(flag);
    d.set_state(travel);

    struct Walk {
        char const* name;
        TilePos from;
        DIRECTION facing;
        uint8_t held;
        unsigned tiles;
        int8_t dx, dy; // The start, in tiles from the group's post.
    };

    constexpr Walk WALKS[] = {
        {"wilderness_venlor_road", positions::VenlorRoadPatrol, EAST, BTN_RIGHT, 6, 0, 3},
        {"wilderness_keep_lawn", positions::KeepLawnPatrol, EAST, BTN_RIGHT, 8, 0, 3},
        {"wilderness_east_road_north", positions::EastRoadPatrolNorth, SOUTH, BTN_DOWN, 8, -4, 2},
        {"wilderness_east_road_south", positions::EastRoadPatrolSouth, SOUTH, BTN_DOWN, 8, -4, 2},
        {"wilderness_east_meadow", positions::EastMeadowMushrooms, EAST, BTN_RIGHT, 6, -6, 3},
        {"wilderness_venlor_fork", positions::VenlorForkManticores, EAST, BTN_RIGHT, 6, -8, 4},
        {"wilderness_lake_shore", positions::LakeChestGuard, EAST, BTN_RIGHT, 6, -14, 3},
        {"wilderness_south_road", positions::SouthRoadWolves, EAST, BTN_RIGHT, 6, -8, 3},
        {"wilderness_far_north", positions::FarNorthSkeletons, EAST, BTN_RIGHT, 6, -9, 3},
        // The castle's ring. Nobody walks the whole of it: the party goes along the roads into the
        // courtyard and across the west bank, and stands where the groups of both banks share a
        // view.
        {"wilderness_ring_courtyard_road", positions::TollBridgeGuard, EAST, BTN_RIGHT, 6, 4, 0},
        {"wilderness_ring_corridor_south", positions::TollBridgeGuard, SOUTH, BTN_DOWN, 6, 5, 4},
        {"wilderness_ring_courtyard", positions::TollBridgeGuard, EAST, 0, 3, 18, 3},
        {"wilderness_ring_lawn", positions::TollBridgeGuard, EAST, 0, 3, 20, 14},
        {"wilderness_ring_north_cliff", positions::TollBridgeGuard, EAST, 0, 3, -1, -11},
        {"wilderness_ring_west_road", positions::TollBridgeGuard, EAST, BTN_RIGHT, 10, -29, 2},
        {"wilderness_ring_west_fork", positions::TollBridgeGuard, EAST, 0, 3, -24, 1},
        {"wilderness_ring_river_bank", positions::TollBridgeGuard, EAST, 0, 3, -6, 3},
    };
    for(Walk const& walk : WALKS) {
        place_player(
            d, {walk.from.area, (uint8_t)(walk.from.x + walk.dx), (uint8_t)(walk.from.y + walk.dy)},
            walk.facing);
        d.advance(0, 48000000); // The companions catch up.
        d.measure_frames();
        for(unsigned i = 0; i < walk.tiles * TILE && !d.battle_address(); ++i)
            d.frame(walk.held);
        require(!d.battle_address(),
                (std::string("a wilderness walk met a fight: ") + walk.name).c_str());
        report_frames(walk.name, d);
    }
}

static void verify_explorer_frames(Device& d, fs::path const& out) {
    add_companions(d);
    Game travel = d.state();
    for(FLAG flag : {FLAG_TROUBLE_STARTED, FLAG_CLEARING_DEFEATED, FLAG_MINE_MARKING_SEEN,
                     FLAG_TROUBLE_REPORTED, FLAG_WATCHMAN_STARTED, FLAG_TOWER_DEFEATED,
                     FLAG_GARRICK_FOUND, FLAG_GARRICK_LEADING, FLAG_GARRICK_AT_RUINS, FLAG_RUINS_SEEN,
                     FLAG_WATCHMAN_REPORTED})
        travel.flags.set_flag(flag);
    d.set_state(travel);

    constexpr TilePos bridge = positions::BramPost;
    place_player(d, {bridge.area, bridge.x, (uint8_t)(bridge.y + 5)}, NORTH);
    d.measure_frames();
    for(unsigned i = 0; d.prompt() == DIALOG_CLOSED; ++i) {
        require(i < 8 * TILE, "Nessa did not call from the bridge");
        d.frame(BTN_UP);
    }
    report_frames("explorer_bridge_approach", d);
    require(d.state().player_is_on_tile<positions::NessaCaller>(),
            "Nessa called from outside the designated tile");
    d.advance(0, 1600000);
    d.capture(out / "nessa-call.pgm");
    read_dialog(d);
    d.tap(BTN_A); // Dismiss the quest notice.
    require(d.state().selected_quest == QUEST_LOST_EXPLORER, "Nessa's quest was not tracked");
    summary("explorer_follow_north", d, 55, BTN_UP);

    // Enter through the passage to regroup the companions, then start in the cell's chamber.
    constexpr TilePos entrance = positions::SunkenHallEntrance;
    place_player(d, {entrance.area, entrance.x, (uint8_t)(entrance.y + 1)}, NORTH);
    for(unsigned i = 0; d.state().area != AREA_SUNKEN_HALL; ++i) {
        require(i < TILE, "the sunken hall passage did not enter");
        d.frame(BTN_UP);
    }

    // The antechamber: Jory's note beside the locked gate, which Nessa's key opens.
    constexpr TilePos gate = positions::SunkenKeyGate;
    place_player(d, {gate.area, gate.x, (uint8_t)(gate.y + 1)}, NORTH);
    d.advance(0, 1600000);
    d.capture(out / "hall-antechamber.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    require(d.prompt() != DIALOG_CLOSED, "the gate did not answer to the key");
    report_frames("explorer_gate", d);
    d.capture(out / "hall-gate-unlock.pgm");
    read_dialog(d);
    require(d.state().get_flag(FLAG_EXPLORER_GATE), "Nessa's key did not unlock the gate");
    d.advance(0, 1600000);
    d.capture(out / "hall-gate-open.pgm");
    constexpr TilePos note = positions::JoryNote;
    place_player(d, {note.area, note.x, (uint8_t)(note.y + 1)}, NORTH);
    d.measure_frames();
    d.tap(BTN_A);
    require(d.prompt() != DIALOG_CLOSED, "Jory's note did not read");
    report_frames("explorer_note", d);
    d.capture(out / "hall-note.pgm");
    read_dialog(d);

    travel = d.state();
    for(FLAG flag : {FLAG_SUNKEN_BLOCKS_SOLVED, FLAG_SUNKEN_LIGHT_SOLVED,
                     enemy_defeated_flag_at(SUNKEN_SPIDER_WEST_SPAWN),
                     enemy_defeated_flag_at(SUNKEN_SPIDER_EAST_SPAWN)})
        travel.flags.set_flag(flag);
    d.set_state(travel);
    constexpr TilePos door = positions::SunkenCellGate;
    place_player(d, {door.area, (uint8_t)(door.x + 1), (uint8_t)(door.y + 4)}, NORTH);
    summary("explorer_cell_closed", d, 3 * TILE, BTN_UP);
    require(find_actor(d, NPC_JORY).id == NPC_JORY, "Jory did not appear in the cell");

    // Set up the final plate so the test measures the real door and Jory's exit.
    using namespace sunken_hall;
    travel = d.state();
    travel.transient_bits.write_bits(PLATE_BIT, PLATE_COUNT, PLATE_PATTERN & ~1u);
    d.set_state(travel);
    constexpr TilePos plate = positions::SunkenPlatesRegion.origin;
    place_player(d, {plate.area, (uint8_t)(plate.x - 1), plate.y}, EAST);
    d.measure_frames();
    for(unsigned i = 0; d.prompt() == DIALOG_CLOSED; ++i) {
        require(i < 2 * TILE, "Jory did not call out from the open cell");
        d.frame(BTN_RIGHT);
    }
    require(d.state().get_flag(FLAG_EXPLORER_FREED), "the final plate did not open the cell");
    report_frames("explorer_cell_opening", d);
    read_dialog(d);
    d.measure_frames();
    for(unsigned i = 0; d.prompt() == DIALOG_CLOSED; ++i) {
        require(i < 10 * TILE, "Jory did not walk out of the cell");
        d.frame(BTN_LEFT);
    }
    report_frames("explorer_cell_jory_walk", d);
    read_dialog(d);
    require(d.state().get_flag(FLAG_EXPLORER_THANKED) &&
                d.state().party.count == PARTY_CAPACITY,
            "Jory did not thank the full party");
}

static void open_journal_probe(Device& d, bool sparse) {
    d.tap(BTN_B);
    d.advance(0, 1600000);
    for(unsigned row = 0; row < PAUSE_JOURNAL - PAUSE_RESUME; ++row)
        d.tap(BTN_DOWN);
    Game paused = d.state();
    paused.flags.set_flag(FLAG_TROUBLE_STARTED);
    paused.flags.set_flag(FLAG_WATCHMAN_STARTED);
    if(sparse)
        paused.flags.set_flag(FLAG_LASER_VAULT_SOLVED);
    d.set_state(paused);

    auto& cpu = d.ab->core_state.cpu;
    cpu.autobreaks.reset(absim::AB_OOB_DEREF);
    cpu.enabled_autobreaks.set(absim::AB_OOB_DEREF);
    Interaction timing(d);
    d.tap(BTN_A);
    d.advance(0, 3200000);
    timing.verify(sparse ? "journal_sparse_open" : "journal_200_open");
}

static void verify_journal_scaling(Device& d) {
    open_journal_probe(d, false);
    {
        Interaction timing(d);
        d.tap(BTN_UP);
        d.tap(BTN_UP);
        d.tap(BTN_UP); // Wrap past the two completed quests to the final active quest.
        d.tap(BTN_A);
        timing.verify("journal_200_scroll_and_detail");
    }
    {
        Interaction timing(d);
        d.tap(BTN_A);
        require(d.state().selected_quest == QUEST_TROUBLE_CLOSE_TO_HOME,
                "the last active quest was not tracked");
        d.tap(BTN_B);
        d.tap(BTN_A);
        d.tap(BTN_A);
        require(d.state().selected_quest == QUEST_NONE, "the tracked first row did not open");
        timing.verify("journal_200_track_and_untrack");
    }
    d.ab->core_state.cpu.enabled_autobreaks.reset(absim::AB_OOB_DEREF);
    d.tap(BTN_B);
    d.tap(BTN_B);
    d.advance(0, 3200000);

    open_journal_probe(d, true);
    {
        Interaction timing(d);
        // Wrap across the failed and completed groups to the lowest active ID.
        for(unsigned row = 0; row < 4; ++row)
            d.tap(BTN_UP);
        timing.verify("journal_sparse_scroll");
    }
    {
        Interaction timing(d);
        d.tap(BTN_A);
        d.tap(BTN_A);
        require(d.state().selected_quest == QUEST_TROUBLE_CLOSE_TO_HOME,
                "the sparse Journal did not reach the last active quest");
        d.tap(BTN_A);
        d.tap(BTN_B);
        timing.verify("journal_sparse_detail_and_tracking");
    }
}

static void verify_battle_load_and_new_game(Device& d) {
    skip_story(d);
    Game saved = d.state();
    saved.gold = 42;
    d.set_state(saved);
    d.tap(BTN_B);
    d.tap(BTN_DOWN); // Save
    d.tap(BTN_A);
    d.tap(BTN_B);
    auto const save = d.sector();

    auto verify_load = [&] {
        d.tap(BTN_A);
        d.frame();
        Game loaded = d.state();
        require(!d.battle_address() && loaded.area == saved.area &&
                    loaded.player.x == saved.player.x && loaded.player.y == saved.player.y &&
                    loaded.gold == saved.gold && !memcmp(&loaded.party, &saved.party, sizeof(Party)) &&
                    loaded.get_flag(FLAG_RAT_DEFEATED),
                "Load did not resume the saved world and party");
        require(d.sector() == save, "Load changed the stored save");
    };

    start_rat_contact(d);
    d.tap(BTN_B);
    require(pause_row_visible(d, 4), "battle menu did not show Load with a save");
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Load
    verify_load();

    start_rat_contact(d);
    d.tap(BTN_B);
    d.tap(BTN_UP); // New Game
    verify_new_game_from_menu(d, save);

    d.tap(BTN_B);
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Load
    verify_load();
}

// Victory and its rewards, the battle menu and passes, Game Over, and replacing play from battle.
// Lets the world fade back in after a battle, until someone speaks.
static void wait_for_speech(Device& d) {
    for(unsigned i = 0; d.prompt() == DIALOG_CLOSED; ++i) {
        require(i < 200, "nobody spoke after the battle");
        d.advance(0, 1600000);
    }
}

// Reads a dialog's pages with A until it asks a question.
static void read_to_question(Device& d) {
    wait_for_speech(d);
    for(unsigned pages = 0; pages < 16; ++pages) {
        d.wait_for_prompt();
        if(d.prompt() == DIALOG_CHOICE || d.prompt() == DIALOG_OPTIONS)
            return;
        require(d.prompt() == DIALOG_MORE || d.prompt() == DIALOG_DONE,
                "expected a text dialog prompt");
        d.tap(BTN_A);
        d.advance(0, 1600000);
    }
    require(false, "the dialog asked no question");
}

// Speaks to Voss from below, and takes the duel he offers: the whole conversation up to the
// formation, which the duel shares with every battle.
static void accept_duel(Device& d) {
    Npc const voss = find_actor(d, NPC_VOSS);
    require(voss.id == NPC_VOSS, "Voss was not in his rooms");
    place_player(d, voss.actor.x, (uint16_t)(voss.actor.y + TILE), NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    read_to_question(d);
    d.tap(BTN_A);
    read_dialog(d);
    d.accept_formation();
}

// Exercise the victory handoff on a fixed pair of clear, adjacent cells.
static void finish_single_enemy(Device& d, ENEMY_ID enemy) {
    BattleState fight = d.battle_state();
    require(fight.unit_count == 2 && fight.units[1].id == enemy, "unexpected boss formation");
    if(enemy != ENEMY_DRAGON)
        fight.field = BATTLEFIELD_GROVE;
    fight.units[0].cell = battle_cell(1, 2);
    fight.units[1].cell = battle_cell(2, 2);
    fight.units[1].hp = 1;
    d.set_battle(fight);
    for(unsigned i = 1; i < BATTLE_COLUMNS; ++i)
        d.tap(BTN_LEFT);
    for(unsigned i = 1; i < BATTLE_ROWS; ++i)
        d.tap(BTN_UP);
    GroveCell cursor{0, 0};
    grove_move_cursor(d, cursor, {1, 2});
    d.tap(BTN_A);
    grove_move_cursor(d, cursor, {2, 2});
    d.tap(BTN_A);
    d.wait_for_battle(fight.activations);
    BattleState won = d.battle_state();
    require(won.ended && won.result == BATTLE_VICTORY, "one blow did not finish the battle");
}

// The duel with the veteran: the traveler fights alone and wins or loses for no gold and no
// experience, a loss is no Game Over, and the traveler is whole again either way. The native tests
// cover the rest of the story.
static void verify_duel(Device& d, fs::path const& out) {
    Game start = d.state();
    require(start.party.count == 1 && !start.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN)),
            "the duel needs the traveler alone");
    // Stonehaven is on the outdoor map, and the traveler comes hurt and short of AP.
    Game town = start;
    town.area = AREA_OUTDOOR;
    town.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    town.player = {(uint16_t)(positions::VeteranDoor.x * TILE),
                   (uint16_t)((positions::VeteranDoor.y + 1) * TILE), NORTH, 0};
    town.npcs = {};
    town.npcs.entering = 1;
    town.party.members[0].hp = 5;
    town.party.members[0].ap = 2;
    // The Backward Burglar is told, so that Voss only talks of the duel.
    for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= FLAG_BURGLAR_REPORTED; ++flag)
        town.flags.set_flag((FLAG)flag);
    d.set_state(town);
    d.prepare_next = true;
    d.frame();
    d.frame();
    enter_house(d, positions::VeteranDoor, AREA_STONEHAVEN_INTERIORS);
    PartyMember const before = d.state().party.members[0];
    uint16_t const gold = d.state().gold;
    auto unpaid = [&](char const* what) {
        Game g = d.state();
        require(!d.battle_address() && g.area == AREA_STONEHAVEN_INTERIORS && g.gold == gold &&
                    g.party.members[0].experience == before.experience &&
                    g.party.members[0].level == before.level &&
                    g.party.members[0].hp == party_max_hp(g.party.members[0]) &&
                    g.party.members[0].ap == before.ap,
                what);
    };

    // The first duel is lost.
    accept_duel(d);
    BattleState low = d.battle_state();
    require(low.unit_count == 2 && low.units[0].team == BATTLE_PARTY &&
                low.units[0].id == battle_party_id(0) && low.units[0].hp == before.hp &&
                low.units[1].team == BATTLE_ENEMY && low.units[1].id == ENEMY_VETERAN,
            "the duel did not set the traveler alone against the veteran");
    low.units[0].hp = BATTLE_MOVE_COST;
    d.set_battle(low);
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Pass spends the traveler's last HP.
    d.tap(BTN_A);
    d.advance(0, 4800000);
    d.tap(BTN_A);
    d.wait_for_battle(low.activations);
    BattleState lost = d.battle_state();
    require(lost.ended && lost.result == BATTLE_DEFEAT, "a fatal Pass did not lose the duel");
    d.advance(0, 1600000);
    d.capture(out / "duel-lost.pgm");
    d.tap(BTN_A);
    wait_for_speech(d);
    read_dialog(d);
    d.advance(0, 4800000);
    unpaid("a lost duel changed the world, the pay or the traveler's health");
    require(!d.state().get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN)),
            "a lost duel recorded a win");

    // The second is won with one blow.
    accept_duel(d);
    finish_single_enemy(d, ENEMY_VETERAN);
    d.advance(0, 1600000);
    d.capture(out / "duel-won.pgm");
    d.tap(BTN_A);
    read_to_question(d);
    d.tap(BTN_A);
    read_dialog(d);
    d.advance(0, 4800000);
    Game joined = d.state();
    require(joined.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN)) && joined.party.count == 2 &&
                joined.party.members[1].id == NPC_VOSS && joined.gold == gold &&
                joined.party.members[0].experience == before.experience &&
                joined.party.members[0].hp == party_max_hp(joined.party.members[0]) &&
                joined.party.members[0].ap == before.ap && !d.battle_address(),
            "a won duel paid, did not heal the traveler or did not enlist the veteran");

    // Take the newly recruited veteran to the quartermaster with the receipt in hand.
    joined.flags.set_flag(FLAG_ARCHIVE_RECEIPT);
    d.set_state(joined);
    leave_house(d, positions::VeteranExit);
    enter_house(d, positions::TollkeeperDoor, AREA_STONEHAVEN_INTERIORS);
    // Walk up the aisle from the door with Voss following.
    for(unsigned i = 0; i < TILE; ++i)
        d.frame(BTN_UP);
    d.frame(BTN_RIGHT);
    d.frame();
    require(d.state().can_interact, "the quartermaster could not be faced from the aisle");
    d.tap(BTN_A);
    d.wait_for_prompt();
    d.capture(out / "iven.pgm");
    require(read_dialog(d) >= 11 && d.state().get_flag(FLAG_UNDERCROFT_KEY),
            "Iven did not settle the boots dispute and hand over the key");

    // The game goes on from where it was.
    start.npcs = {};
    start.npcs.entering = 1;
    d.set_state(start);
    d.prepare_next = true;
    d.frame();
    d.frame();
    std::cout
        << "{\"result\":\"PASS\",\"scenario\":\"duel lost, duel won and the veteran joins\"}\n";
}

// Whether the rubbing scene of the mark at `mark` is on the stage: its decal, and the traveler on
// the mark's lower left cell. The workspace keeps what a scene left in it after the scene ends, so
// a scene is playing only while the story's request for it stands.
static bool rubbing_scene_showing(Device const& d, TilePos mark) {
    CutsceneStage const stage = cutscene_stage(d);
    return d.state().get_flag(FLAG_CUTSCENE_PENDING) &&
           stage.decal_frame == OVERLAY_SCORCH_NORTH_WEST + 1 && stage.decal_x == mark.x &&
           stage.decal_y == mark.y && (stage.actors[0].flags & CUTSCENE_ACTOR_PRESENT) &&
           stage.actors[0].row == 0 && stage.actors[0].x == mark.x * TILE &&
           stage.actors[0].y == (mark.y + 1) * TILE;
}

// Whether a cutscene with the traveler in the first slot and `other` in the second is on the stage.
static bool pair_scene_showing(Device const& d, uint8_t other_row) {
    CutsceneStage const stage = cutscene_stage(d);
    return d.state().get_flag(FLAG_CUTSCENE_PENDING) && !stage.decal_frame &&
           (stage.actors[0].flags & CUTSCENE_ACTOR_PRESENT) && stage.actors[0].row == 0 &&
           (stage.actors[1].flags & CUTSCENE_ACTOR_PRESENT) && stage.actors[1].row == other_row &&
           !stage.actors[2].flags;
}

// Lets a scene play on, reading each page that it speaks, until `done` holds, and returns the
// number of pages. Every poll is a tenth of a second. With a name, it keeps a capture of the
// scene about once a second, and of each page.
template <typename Done>
static unsigned play_scene(Device& d, Done done, char const* what, fs::path const& captures = {}) {
    unsigned pages = 0, shots = 0;
    auto capture = [&] {
        if(!captures.empty() && shots < 40)
            d.capture(fs::path(captures.string() + "-" + std::to_string(100 + shots++) + ".pgm"));
    };
    for(unsigned polls = 0; !done(); ++polls) {
        require(polls < 1200, what);
        d.advance(0, 1600000);
        if(d.prompt() != DIALOG_CLOSED) {
            d.advance(0, 4800000);
            capture();
            pages += read_dialog(d);
        } else if(caption_waits(d)) {
            // It waits for as long as the player does.
            d.advance(0, 3200000);
            require(caption_waits(d), "a caption did not wait for A");
            verify_caption_centered(d);
            capture();
            d.tap(BTN_A);
            require(!caption_waits(d), "A did not answer a caption");
            ++d.captions;
        } else if(polls % (d.state().area == AREA_SEAL_CHAMBER ? 3 : 10) == 0) {
            // A periodic sample can land on a full fade between scenes.
            d.ab->advance(0);
            auto const& pixels = d.ab->peripherals.display.filtered_pixels;
            if(std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; }))
                capture();
        }
    }
    return pages;
}

// Stands the traveler `dx` and `dy` tiles from a mark in the open country, with whatever flags the
// state holds, and walks toward the mark with `button` until its scene starts. Returns the number
// of frames it took.
static unsigned walk_onto_mark(Device& d, Game state, TilePos mark, int dx, int dy,
                               DIRECTION facing, uint8_t button, bool expect_scene) {
    state.area = AREA_OUTDOOR;
    state.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    state.player = {(uint16_t)((mark.x + dx) * TILE), (uint16_t)((mark.y + dy) * TILE), facing, 0};
    state.npcs = {};
    state.npcs.entering = 1;
    d.set_state(state);
    d.prepare_next = true;
    d.frame();
    d.frame();
    d.advance(0, 1600000);
    unsigned frames = 0;
    for(; frames < 8 * TILE && !rubbing_scene_showing(d, mark); ++frames)
        d.advance(button, 320000);
    require(rubbing_scene_showing(d, mark) == expect_scene,
            expect_scene ? "stepping onto the mark did not begin its scene"
                         : "a mark began its scene for a traveler with no paper");
    d.advance(0, 800000);
    return frames;
}

// Push the ruin slab, watch the first and last copies, then follow the story to the bridge.
static void verify_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    constexpr TilePos RUINS = positions::RuinsMark;
    Game const start = d.state();
    require(start.party.count == 1 && !start.get_flag(FLAG_RUBBINGS_STARTED) &&
                !start.get_flag(FLAG_CUTSCENE_PENDING),
            "the scenes need the traveler alone and before the quest");

    // Until the traveler has the paper, a mark is scenery that nothing happens on.
    walk_onto_mark(d, start, RUINS, 4, 0, WEST, BTN_LEFT, false);
    require(!d.state().get_flag(FLAG_CUTSCENE_PENDING) && d.prompt() == DIALOG_CLOSED,
            "a mark asked for a scene before the quest");

    // Push from the southern half of the ruin, across the chunk boundary.
    Game papered = start;
    papered.flags.set_flag(FLAG_RUBBINGS_STARTED);
    papered.transient_bits.set_flag(23); // The first hint has already been read.
    d.set_state(papered);
    place_player(d, {RUINS.area, RUINS.x + 1, RUINS.y + 1}, NORTH);
    d.advance(0, 3200000);
    d.capture(out / "scenes" / "slab.pgm");
    require(!d.state().get_flag(FLAG_CUTSCENE_PENDING), "covered ruin started a copy");
    d.measure_frames();
    unsigned const serial_before = d.serial();
    d.tap(BTN_A);
    for(unsigned i = 0; !rubbing_scene_showing(d, RUINS); ++i) {
        require(i < 80, "pushing the slab did not uncover the mark");
        d.advance(0, 320000);
    }
    papered.transient_bits.set_flag(17);
    Game const standing = d.state();
    require(standing.get_flag(FLAG_CUTSCENE_PENDING) && !standing.get_flag(FLAG_RUBBED_RUINS),
            "the scene did not ask for itself before it played");
    unsigned lines = play_scene(
        d, [&] { return d.state().get_flag(FLAG_RUBBED_RUINS); },
        "the rubbing scene did not record the copy", out / "scenes" / "rubbing");
    d.advance(0, 4800000);
    Game const copied = d.state();
    require(lines >= 1 && d.prompt() == DIALOG_CLOSED && !copied.get_flag(FLAG_CUTSCENE_PENDING) &&
                !copied.get_flag(FLAG_RUBBED_EAST) && !copied.get_flag(FLAG_RUBBED_OAK) &&
                !copied.get_flag(FLAG_RUBBED_QUARRY),
            "the rubbing did not leave exactly one copy");
    require(copied.area == AREA_OUTDOOR && copied.player.x == standing.player.x &&
                copied.player.y == standing.player.y,
            "the rubbing scene moved the traveler");
    d.advance(BTN_RIGHT, 3200000);
    d.advance(BTN_LEFT, 3200000);
    require(d.prompt() == DIALOG_CLOSED && !d.state().get_flag(FLAG_CUTSCENE_PENDING),
            "a copied mark asked for its scene again");
    report_frames("rubbing_cutscene", d);
    require(d.serial() != serial_before, "exploration did not go on after the scene");

    // The last mark's copy says that it is the last.
    Game last = papered;
    for(FLAG flag : {FLAG_RUBBED_EAST, FLAG_RUBBED_OAK, FLAG_RUBBED_QUARRY})
        last.flags.set_flag(flag);
    d.measure_frames();
    walk_onto_mark(d, last, RUINS, 4, 0, WEST, BTN_LEFT, true);
    lines = play_scene(
        d, [&] { return d.state().get_flag(FLAG_RUBBED_RUINS); },
        "the last rubbing scene did not record the copy", out / "scenes" / "rubbing-last");
    d.advance(0, 4800000);
    require(lines >= 3 && d.state().get_flag(FLAG_RUBBED_RUINS) &&
                !d.state().get_flag(FLAG_CUTSCENE_PENDING),
            "the fourth rubbing did not say that it was the last");
    report_frames("last_copy", d);

    // A scene that is skipped still records the copy: B shows the prompt, and a second B skips.
    walk_onto_mark(d, last, RUINS, 4, 0, WEST, BTN_LEFT, true);
    d.advance(0, 4800000);
    d.tap(BTN_B);
    d.advance(0, 1600000);
    d.tap(BTN_B);
    d.advance(0, 8000000);
    Game const skipped = d.state();
    require(skipped.flags.read_bits(FLAG_RUBBED_EAST, 4) == 15 &&
                !skipped.get_flag(FLAG_CUTSCENE_PENDING) && d.prompt() == DIALOG_CLOSED,
            "a skipped rubbing scene did not record the copy and return to the world");

    // Ulf, with the ore, takes it to the forge, and the traveler watches him work. The fang is in
    // hand only after the scene, and a conversation more.
    enter_house(d, positions::SmithyDoor, AREA_STONEHAVEN_INTERIORS);
    Game smithy = d.state();
    for(FLAG flag : {FLAG_COLD_IRON_STARTED, FLAG_COLD_IRON_ORE})
        smithy.flags.set_flag(flag);
    d.set_state(smithy);
    face_npc(d, NPC_ULF);
    d.measure_frames();
    d.tap(BTN_A);
    lines =
        play_scene(d, [&] { return pair_scene_showing(d, 6); }, "the forging scene did not begin");
    require(lines == 1 && !d.state().get_flag(FLAG_COLD_IRON_FORGED) &&
                d.state().get_flag(FLAG_CUTSCENE_PENDING),
            "Ulf did not speak once before the forge, or the forge was recorded early");
    Game const watching = d.state();
    play_scene(
        d, [&] { return d.state().get_flag(FLAG_COLD_IRON_FORGED); },
        "the forging scene did not record the fang", out / "scenes" / "forging");
    d.advance(0, 4800000);
    Game const forged = d.state();
    require(forged.get_flag(FLAG_COLD_IRON_FORGED) && !forged.get_flag(FLAG_CUTSCENE_PENDING) &&
                !forged.get_flag(FLAG_COLD_IRON_REPORTED) && d.prompt() == DIALOG_CLOSED &&
                forged.area == AREA_STONEHAVEN_INTERIORS && forged.player.x == watching.player.x &&
                forged.player.y == watching.player.y &&
                !forged.get_flag(equipment_flag(ITEM_IRON_FANG)),
            "the forging scene did not leave the fang to the next word");
    report_frames("forging_cutscene", d);
    leave_house(d, positions::SmithyExit);

    // Anselm, handed the copies Edda read, reads them, is thanked and paid, and takes them to the
    // abbot while the traveler watches.
    enter_house(d, positions::ScriptoriumDoor, AREA_ABBEY_INTERIORS);
    Game scriptorium = d.state();
    for(FLAG flag : {FLAG_RUBBINGS_STARTED, FLAG_RUBBED_EAST, FLAG_RUBBED_OAK, FLAG_RUBBED_QUARRY,
                     FLAG_RUBBED_RUINS, FLAG_RUBBINGS_SHOWN})
        scriptorium.flags.set_flag(flag);
    d.set_state(scriptorium);
    face_npc(d, NPC_ANSELM);
    d.measure_frames();
    d.tap(BTN_A);
    // The quest panels wait for A as the conversation goes on, so press it through them.
    for(unsigned polls = 0; !pair_scene_showing(d, 36); ++polls) {
        require(polls < 1200, "the copies scene did not begin");
        d.advance(0, 1600000);
        if(d.prompt() != DIALOG_CLOSED)
            read_dialog(d);
        else if(!d.state().get_flag(FLAG_CUTSCENE_PENDING) || polls % 4 == 3)
            d.tap(BTN_A);
    }
    require(d.state().get_flag(FLAG_RUBBINGS_REPORTED),
            "the copies scene began before the quest ended");
    unsigned const gold = d.state().gold;
    lines = play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "the copies scene did not end", out / "scenes" / "copies");
    d.advance(0, 4800000);
    // Seven boxes are spoken: in the scriptorium, on meeting the abbot, and after he has read.
    require(lines >= 7 && d.prompt() == DIALOG_CLOSED && d.state().gold == gold &&
                d.state().area == AREA_ABBEY_INTERIORS,
            "Anselm did not walk the traveler to the abbot and speak, or the scene paid again");
    require(d.state().selected_quest == QUEST_FALLEN_BROTHER &&
                !d.state().get_flag(FLAG_FALLEN_OSWIN),
            "the copies scene did not leave Oswin tracked");
    report_frames("copies_cutscene", d);
    leave_house(d, positions::ScriptoriumExit);

    // Exercise the stair transition and beam overlay on the device. Native tests cover the
    // conversations, so start with Matthias's clue and the lower room already clear.
    enter_house(d, positions::DormitoryDoor, AREA_ABBEY_INTERIORS);
    Game dormitory = d.state();
    for(FLAG flag : {FLAG_FALLEN_OSWIN, FLAG_FALLEN_CLUE, FLAG_FALLEN_STAIR,
                     enemy_defeated_flag_at(CELLAR_SLIME_SPAWN),
                     enemy_defeated_flag_at(CELLAR_EYE_SPAWN)})
        dormitory.flags.set_flag(flag);
    d.set_state(dormitory);
    auto face_from_south = [&](TilePos cell) {
        place_player(d, {cell.area, cell.x, (uint8_t)(cell.y + 1)}, NORTH);
        d.advance(0, 1600000);
    };
    face_from_south(positions::DormitoryStair);
    d.capture(out / "scenes" / "dormitory-stair.pgm");
    for(unsigned i = 0; i < 2 * TILE && d.state().area == AREA_ABBEY_INTERIORS; ++i)
        d.frame(BTN_UP);
    d.advance(0, 4800000);
    require(d.state().area == AREA_MALREC_CELLAR, "the dormitory stair did not descend");
    d.measure_frames();
    for(TilePos mirror : {positions::MalrecCellarMirrorA, positions::MalrecCellarMirrorB,
                          positions::MalrecCellarMirrorC}) {
        face_from_south(mirror);
        require(d.state().can_interact, "a cellar mirror could not turn");
        d.tap(BTN_A);
    }
    face_from_south(positions::MalrecCellarDesk);
    require(d.state().get_flag(FLAG_FALLEN_LIT) && d.state().can_interact,
            "the beam did not unlock Malrec's desk");
    d.capture(out / "scenes" / "cellar-lock.pgm");
    report_frames("cellar_mirrors", d);
    d.tap(BTN_A);
    read_dialog(d);
    require(d.state().get_flag(FLAG_FALLEN_NOTEBOOK), "the notebook was not collected");
    leave_house(d, positions::MalrecCellarExit);
    require(d.state().area == AREA_ABBEY_INTERIORS, "the cellar did not return to the dormitory");
    leave_house(d, positions::DormitoryExit);

    // Hand the notebook to Anselm and close the new objective while another quest is tracked.
    enter_house(d, positions::ScriptoriumDoor, AREA_ABBEY_INTERIORS);
    Game report = d.state();
    report.flags.set_flag(FLAG_FORD_STARTED);
    report.selected_quest = QUEST_SERPENT_FORD;
    d.set_state(report);
    face_npc(d, NPC_ANSELM);
    d.tap(BTN_A);
    read_dialog(d);
    d.advance(0, 3200000);
    require(d.state().get_flag(FLAG_FALLEN_REPORTED) &&
                d.state().selected_quest == QUEST_SERPENT_FORD &&
                !d.state().get_flag(FLAG_ARCHIVE_OPEN),
            "the notebook report replaced the tracked quest");
    unsigned const report_serial = d.serial();
    d.tap(BTN_A);
    d.advance(0, 3200000);
    require(d.serial() == report_serial, "the new objective did not wait for dismissal");
    d.capture(out / "scenes" / "ask-edda.pgm");
    d.tap(BTN_B);
    d.advance(0, 3200000);
    if(d.serial() == report_serial) {
        d.tap(BTN_A); // A level-up panel can follow the quest notices.
        d.advance(0, 3200000);
    }
    require(d.serial() != report_serial && d.state().selected_quest == QUEST_SERPENT_FORD,
            "closing the map search replaced the tracked quest");
    leave_house(d, positions::ScriptoriumExit);

    // Watch the first gate on the actual device, including the sliding stone's actor. Pettifer is
    // already in his cell, for a traveler who beat him before looking for the map.
    enter_house(d, positions::KeepDoor, AREA_STONEHAVEN_FORTRESS);
    Game keep = d.state();
    for(FLAG flag : {FLAG_ARCHIVE_OPEN, FLAG_ARCHIVE_RECEIPT, FLAG_UNDERCROFT_KEY})
        keep.flags.set_flag(flag);
    for(uint16_t flag = FLAG_ROSE_STARTED; flag <= FLAG_ROSE_REPORTED; ++flag)
        keep.flags.set_flag((FLAG)flag);
    d.set_state(keep);
    face_from_south(positions::UndercroftDoor);
    d.tap(BTN_A);
    d.advance(0, 4800000);
    require(d.state().area == AREA_UNDERCROFT, "the armory door did not open");
    require(find_actor(d, NPC_PETTIFER).id == NPC_PETTIFER, "Pettifer is not in his cell");
    face_from_south(positions::UndercroftSouthStone);
    constexpr TilePos gate = positions::UndercroftSouthGate;
    d.measure_frames();
    for(unsigned ticks = 0; d.cached_tile(gate.x, gate.y) != DUNGEON_TILE_PORTCULLIS; ++ticks) {
        require(ticks < 180, "the gate did not drop");
        d.frame();
    }
    d.frame();
    d.capture(out / "scenes" / "gate-closed.pgm");
    for(unsigned ticks = 0; d.cached_tile(gate.x, gate.y) != DUNGEON_TILE_ARCHWAY; ++ticks) {
        require(ticks < 180, "the gate did not rise");
        d.frame();
    }
    d.frame();
    d.capture(out / "scenes" / "gate-open.pgm");
    d.frame(BTN_A);
    for(unsigned i = 0; i < TILE / 2; ++i)
        d.frame();
    d.capture(out / "scenes" / "stone-moving.pgm");
    for(unsigned i = 0; i <= TILE; ++i)
        d.frame();
    require(d.state().get_flag(FLAG_SOUTH_GATE_WEDGED), "the stone did not wedge the gate");
    face_from_south(positions::UndercroftSouthTrap);
    d.capture(out / "scenes" / "spike-floor.pgm");
    report_frames("undercroft", d);
    leave_house(d, positions::UndercroftExit);
    leave_house(d, positions::KeepExit);

    // Finish the map conversation, advance the reward panels, and wait for Malrec's visitor.
    enter_house(d, positions::ArchiveDoor, AREA_STONEHAVEN_INTERIORS);
    Game archive = d.state();
    for(FLAG flag : {FLAG_NORTH_GATE_WEDGED, enemy_defeated_flag_at(UNDERCROFT_RAT_SPAWN),
                     enemy_defeated_flag_at(UNDERCROFT_GHOST_SPAWN), FLAG_SEAL_MAP})
        archive.flags.set_flag(flag);
    d.set_state(archive);
    face_from_south(positions::EddaTable);
    d.tap(BTN_A);
    for(unsigned i = 0; d.state().area != AREA_RITUAL; ++i) {
        require(i < 300, "the map did not lead to Venlor");
        d.advance(0, 1600000);
        if(d.prompt() != DIALOG_CLOSED)
            read_dialog(d);
        else if(d.state().area != AREA_RITUAL)
            d.tap(BTN_A);
    }
    bool summoned = false;
    lines = play_scene(
        d, [&] {
            CutsceneStage const stage = cutscene_stage(d);
            if(d.state().area == AREA_RITUAL && stage.actors[0].row == 31 &&
               stage.actors[1].row == 22 && (stage.actors[1].flags & CUTSCENE_ACTOR_PRESENT))
                summoned = true;
            return !d.state().get_flag(FLAG_CUTSCENE_PENDING);
        },
        "Malrec's second summoning did not finish", out / "scenes" / "slime-again");
    d.advance(0, 4800000);
    require(summoned && lines >= 3 && d.state().area == AREA_STONEHAVEN_INTERIORS &&
                d.state().get_flag(FLAG_SEAL_MAP_READ) && d.state().gold == archive.gold + 80,
            "Malrec's summoning lost its slime, the Archive, or the reward");
    require(d.state().selected_quest == QUEST_FIFTH_SEAL, "Edda lost the route home");
    leave_house(d, positions::ArchiveExit);

    // Move both logs on the device, then watch Tamsin cross after the last pull.
    Game yard = d.state();
    yard.flags.set_flag(FLAG_BRIDGE_ACCEPTED);
    yard.flags.set_flag(enemy_defeated_flag_at(TIMBER_BEETLES_SPAWN));
    yard.selected_quest = QUEST_SHORTER_ROAD;
    d.set_state(yard);
    constexpr auto north = positions::NorthRunnerRegion.origin;
    constexpr auto south = positions::SouthRunnerRegion.origin;
    place_player(d, {north.area, north.x, north.y - 1}, SOUTH);
    d.advance(0, 3200000);
    d.capture(out / "scenes" / "runners.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    d.advance(0, 3200000);
    require(d.state().flags.read_bits(FLAG_NORTH_RUNNER, 2) == 1, "the north log did not roll");
    face_from_south({south.area, south.x, south.y + 2});
    d.tap(BTN_A);
    d.advance(0, 3200000);
    require(d.state().flags.read_bits(FLAG_SOUTH_RUNNER, 2) == 1, "the south log did not roll");
    report_frames("bridge_yard", d);
    Game west = d.state();
    west.flags.write_bits(FLAG_NORTH_RUNNER, 2, 2);
    west.flags.write_bits(FLAG_SOUTH_RUNNER, 2, 2);
    west.flags.set_flag(FLAG_HAULING_LINE);
    west.flags.set_flag(FLAG_LINE_LOOPED);
    west.flags.write_bits(FLAG_DECK_LENGTH, 2, 2);
    d.set_state(west);
    face_from_south(positions::Windlass);
    d.capture(out / "scenes" / "windlass.pgm");
    d.tap(BTN_A);
    // The last pull speaks over the yard, and the passage to the landing then leads into the scene
    // from black: the screen comes back from black once, for the scene, and not for the world first.
    require(d.prompt() != DIALOG_CLOSED, "the last pull said nothing");
    lines = read_dialog(d);
    unsigned fade_ins = 0;
    bool dark = false;
    for(unsigned i = 0; i < 600 && d.prompt() == DIALOG_CLOSED; ++i) {
        d.advance(0, 320000);
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        bool const lit = std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; });
        if(lit && dark)
            ++fade_ins;
        dark = !lit;
    }
    require(d.prompt() != DIALOG_CLOSED && fade_ins == 1,
            "the passage to the landing did not lead into the crossing with a single fade in");
    bool crossing = true;
    lines += play_scene(
        d,
        [&] {
            if(d.state().get_flag(FLAG_CUTSCENE_PENDING))
                crossing = true;
            return crossing && !d.state().get_flag(FLAG_CUTSCENE_PENDING);
        },
        "Tamsin did not cross", out / "scenes" / "crossing");
    d.advance(0, 4800000);
    require(lines >= 6 && d.cached_tile(positions::BridgeDeckRegion.origin.x,
                                        positions::BridgeDeckRegion.origin.y) == TILE_BRIDGE_WEST,
            "the walk across the last span did not leave an open crossing");
}

static void verify_doorway(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    Game rat = d.state();
    for(FLAG flag : {FLAG_RAT_SIGHTED, FLAG_CLASSES_CHOSEN, FLAG_RAT_DEFEATED, FLAG_RAT_REPORTED,
                     FLAG_MENU_PARTY, FLAG_MENU_SUPPLIES})
        rat.flags.clear_flag(flag);
    rat.area = AREA_VILLAGE_INTERIORS;
    rat.dimensions = {VILLAGE_INTERIORS_WIDTH, VILLAGE_INTERIORS_HEIGHT};
    rat.player = {(positions::RatNest.x - 3) * TILE, positions::RatNest.y * TILE, EAST, 0};
    rat.npcs = {};
    rat.npcs.entering = 1;
    d.set_state(rat);
    d.prepare_next = true;
    d.measure_frames();
    play_scene(
        d, [&] { return d.state().get_flag(FLAG_RAT_SIGHTED); },
        "the rat never reached the doorway", out / "scenes" / "rat");
    d.advance(0, 16000000);
    require(!d.state().get_flag(FLAG_CLASSES_CHOSEN) && !d.battle_address(),
            "the doorway skipped class selection");
    // The room keeps what the rat wrecked: a spilled drawer, and a smashed pot with its soil.
    auto const wreck = positions::RatWreck;
    require(d.cached_tile(wreck.x, wreck.y) == HOUSE_TILE_DEBRIS &&
                d.cached_tile(wreck.x - 2, wreck.y + 2) == HOUSE_TILE_POT_BROKEN &&
                d.cached_tile(wreck.x - 1, wreck.y + 2) == HOUSE_TILE_DEBRIS,
            "the rat's wreckage did not stay in the room");
    d.capture(out / "scenes" / "classes.pgm");
    report_frames("rat_door", d);
    std::cout << R"({"result":"PASS","scenario":"doorway"})" << '\n';
}

static void verify_village(Device& d, fs::path const& out) {
    using namespace positions;
    fs::create_directories(out / "scenes");
    Game const start = d.state();
    add_companions(d);
    Game field = d.state();
    field.flags.set_flag(FLAG_RUBBINGS_STARTED);
    field.selected_quest = QUEST_RUBBINGS;
    field.npcs = {};
    field.npcs.entering = 1;
    field.player = {MeadowSurvey.x * TILE, (MeadowSurvey.y + 1) * TILE, SOUTH, 0};
    d.set_state(field);
    d.prepare_next = true;
    d.measure_frames();
    for(unsigned i = 0; i < 64; ++i)
        d.frame();
    d.capture(out / "scenes" / "meadow.pgm");
    report_frames("meadow_party", d);
    place_player(d, {EastMark.area, EastMark.x - 1, EastMark.y}, EAST);
    d.capture(out / "scenes" / "west-ring.pgm", true);
    place_player(d, {EastMark.area, EastMark.x + 2, EastMark.y}, WEST);
    d.capture(out / "scenes" / "east-ring.pgm", true);
    place_player(d, {OakOldCut.area, OakOldCut.x + 1, OakOldCut.y}, WEST);
    d.advance(0, 1600000);
    d.capture(out / "scenes" / "oak.pgm");
    place_player(d, {QuarryBrake.area, QuarryBrake.x + 1, QuarryBrake.y}, WEST);
    d.advance(0, 1600000);
    d.capture(out / "scenes" / "quarry.pgm");

    Game castle = start;
    castle.area = AREA_VENLOR;
    castle.dimensions = {VENLOR_WIDTH, VENLOR_HEIGHT};
    castle.player = {VenlorDrawing.x * TILE, (VenlorDrawing.y + 1) * TILE, NORTH, 0};
    castle.npcs = {};
    castle.npcs.entering = 1;
    castle.flags.set_flag(FLAG_VENLOR_OPEN);
    d.set_state(castle);
    d.prepare_next = true;
    d.frame();
    d.frame();
    d.advance(0, 1600000);
    d.tap(BTN_A);
    wait_for_speech(d);
    d.wait_for_prompt();
    d.capture(out / "scenes" / "drawing.pgm");
    read_dialog(d);
    d.advance(0, 4800000);

    Game defense = start;
    defense.player = {(BramBesideBridge.x - 1) * TILE, BramBesideBridge.y * TILE, EAST, 0};
    defense.npcs = {};
    defense.npcs.entering = 1;
    defense.selected_quest = QUEST_LAST_CROSSING;
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_BRAM_WARNED, FLAG_LANE_CLEAR, FLAG_ROOK_SAFE,
                     FLAG_MINE_QUEST_REPORTED, FLAG_EXPLORER_REPORTED, FLAG_COLD_IRON_REPORTED,
                     FLAG_VENLOR_KEY, FLAG_BRIDGE_BUILT})
        defense.flags.set_flag(flag);
    defense.flags.set_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
    d.set_state(defense);
    d.prepare_next = true;
    d.frame();
    d.frame();
    d.advance(0, 1600000);
    d.measure_frames();
    d.tap(BTN_A);
    read_to_question(d);
    d.capture(out / "scenes" / "topics.pgm");
    d.tap(BTN_DOWN);
    d.tap(BTN_DOWN);
    d.tap(BTN_A);
    read_to_question(d);
    d.tap(BTN_A);
    wait_for_speech(d);
    play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "the watch never took their posts", out / "scenes" / "helpers");
    d.accept_formation();
    report_frames("village_defense", d);
    require(d.battle_state().unit_count == 3, "both guarded lanes should leave two attackers");
    std::cout << R"({"result":"PASS","scenario":"village"})" << '\n';
}

static void verify_breach(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    unsigned lines;
    // The chamber hands the same workspace from scene to battle and back to scene.
    Game mine = d.state();
    for(FLAG flag : {FLAG_SELLA_MET, FLAG_MINE_STAIR, FLAG_MINE_POINTS, FLAG_TIMBER_BROKEN,
                     FLAG_MINE_DRAINED, FLAG_HOLLOW_SHORTCUT})
        mine.flags.set_flag(flag);
    mine.flags.set_flag(FLAG_SEAL_MAP_READ);
    mine.selected_quest = QUEST_HOLLOW_MOUNTAIN;
    mine.party.members[0].ap = 0;
    mine.party.members[0].experience = 0;
    mine.area = AREA_HOLLOW_MOUNTAIN;
    mine.dimensions = {HOLLOW_MOUNTAIN_WIDTH, HOLLOW_MOUNTAIN_HEIGHT};
    mine.player = {positions::HollowDoor.x * TILE, (positions::HollowDoor.y + 1) * TILE, NORTH, 0};
    mine.npcs = {};
    mine.npcs.entering = 1;
    d.set_state(mine);
    d.prepare_next = true;
    d.frame();
    d.frame();
    d.measure_frames();
    for(unsigned i = 0; i < 2 * TILE && d.state().area == AREA_HOLLOW_MOUNTAIN; ++i)
        d.frame(BTN_UP);
    require(d.state().area == AREA_SEAL_CHAMBER, "the tunnel did not reach the fifth seal");
    wait_for_speech(d);
    lines = play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "Malrec did not introduce the seal", out / "scenes" / "arrival");
    d.advance(0, 6400000);
    require(lines >= 5 && !d.battle_address() && !d.state().get_flag(FLAG_VENLOR_KEY) &&
                d.state().transient_bits.read_byte(0) == 8,
            "arrival did not release control");
    report_frames("seal_arrival", d);
    d.measure_frames();
    // A tile northwest of the ring's middle lies between the lanes, with most of the slimes in view.
    constexpr auto ring = positions::SealChamberRing;
    place_player(d, {ring.area, ring.x - 1, ring.y - 1}, SOUTH);
    for(unsigned i = 0; i < 128; ++i)
        d.frame();
    report_frames("seal_patrol", d);
    require(!d.battle_address(), "a slime attacked off its lane");
    d.capture(out / "scenes" / "patrol.pgm", true);
    // A slime that touches the traveler starts a fight, and stays away once beaten.
    place_player(d, ring, SOUTH);
    for(unsigned i = 0; i < 300 && !d.battle_address(); ++i)
        d.advance(0, 320000);
    require(d.battle_address() != 0, "no slime attacked");
    d.accept_formation();
    finish_single_enemy(d, ENEMY_SLIME);
    d.tap(BTN_A);
    d.advance(0, 4800000);
    require(!d.battle_address() && d.state().transient_bits.read_byte(2) == 1 << 1,
            "the beaten slime was not recorded");
    // The other slimes are cleared away, so the crystals can be reached without more fights.
    Game cleared = d.state();
    cleared.transient_bits.write_byte(2, 0xFF);
    d.set_state(cleared);
    constexpr auto west_orb = positions::SealWest;
    constexpr auto east_orb = positions::SealEast;
    place_player(d, {west_orb.area, west_orb.x + 1, west_orb.y}, WEST);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    wait_for_speech(d);
    read_dialog(d);
    d.advance(0, 3200000);
    require(d.state().transient_bits.read_byte(0) == 9 && !d.battle_address(), "first crystal");
    d.capture(out / "scenes" / "dark.pgm");
    d.tap(BTN_A);
    require(d.state().transient_bits.read_byte(0) == 9, "duplicate crystal counted");
    place_player(d, {west_orb.area, positions::SealChamberRing.x + 1, west_orb.y - 1}, NORTH);
    d.capture(out / "scenes" / "remaining-beams.pgm", true);
    constexpr auto north_orb = positions::SealNorth;
    place_player(d, {north_orb.area, north_orb.x, north_orb.y + 1}, NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    wait_for_speech(d);
    read_dialog(d);
    d.advance(0, 3200000);
    require(d.state().transient_bits.read_byte(0) == 11 && !d.battle_address() &&
                !d.state().get_flag(FLAG_CUTSCENE_PENDING),
            "two dark crystals ended the spell");
    place_player(d, {east_orb.area, east_orb.x - 1, east_orb.y}, EAST);
    d.advance(0, 1600000);
    d.measure_frames();
    d.tap(BTN_A);
    wait_for_speech(d);
    lines = play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "Malrec did not flee", out / "scenes" / "king");
    require(lines >= 6, "the meeting with Malrec ended early");
    d.accept_formation();
    report_frames("king_slime_arrival", d);
    finish_single_enemy(d, ENEMY_KING_SLIME);
    d.tap(BTN_A);
    wait_for_speech(d);
    bool pack = false;
    lines = play_scene(
        d, [&] {
            if(d.state().get_flag(FLAG_CUTSCENE_PENDING))
                pack = true;
            return pack && !d.state().get_flag(FLAG_CUTSCENE_PENDING);
        },
        "the monsters never left the chamber", out / "scenes" / "breakout");
    require(lines >= 3 && d.state().get_flag(FLAG_VENLOR_KEY) &&
                d.state().selected_quest == QUEST_HOLLOW_MOUNTAIN,
            "the king's defeat lost the key or the warning");
    d.advance(0, 4800000);

    // The guest must be between frames, or the one in progress can overwrite the injected scene.
    d.frame();
    Game defense = d.state();
    defense.area = AREA_OUTDOOR;
    defense.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    constexpr auto post = positions::BramBesideBridge;
    defense.player = {(post.x - 1) * TILE, post.y * TILE, EAST, 0};
    defense.npcs = {};
    defense.npcs.entering = 1;
    defense.selected_quest = QUEST_LAST_CROSSING;
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_BRAM_WARNED, FLAG_LANE_CLEAR, FLAG_ROOK_SAFE,
                     FLAG_WAVE_HELD, FLAG_BRIDGE_BUILT})
        defense.flags.set_flag(flag);
    defense.party.members[0].ap = 0;
    defense.party.members[0].experience = 0;
    d.set_state(defense);
    d.prepare_next = true;
    d.frame();
    d.frame();
    d.advance(0, 1600000);
    d.measure_frames();
    d.tap(BTN_A);
    read_to_question(d);
    d.tap(BTN_A);
    wait_for_speech(d);
    play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "the giant did not reach the bridge", out / "scenes" / "giant");
    d.accept_formation();
    report_frames("stone_giant_arrival", d);
    d.capture(out / "scenes" / "giant-battle.pgm", true);
    finish_single_enemy(d, ENEMY_STONE_GIANT);
    d.tap(BTN_A);
    wait_for_speech(d);
    play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); }, "the village never returned",
        out / "scenes" / "apology");
    d.advance(0, 4800000);
    require(!d.state().get_flag(FLAG_EDDA_PLAN) && !d.battle_address(),
            "aftermath replayed the fight");
    require(d.state().get_flag(FLAG_GIANT_DEFEATED), "the giant survived the defense");
    // Cross the bridge on foot so the north bank enters the terrain cache.
    for(unsigned i = 0; i < 2 * TILE && d.state().player.x > positions::BramPost.x * TILE; ++i)
        d.frame(BTN_LEFT);
    for(unsigned i = 0; i < 5 * TILE && d.state().player.y > (positions::EddaBridge.y + 1) * TILE; ++i)
        d.frame(BTN_UP);
    require(find_actor(d, NPC_EDDA).assigned_site == positions::EddaBridge,
            "Edda did not appear on the north bank after battle");

    Game finale = d.state();
    for(FLAG flag : {FLAG_EDDA_PLAN, FLAG_VENLOR_OPEN, FLAG_BANQUET_CLEAR, FLAG_CELLS_CLEAR,
                     FLAG_FIRST_SUMMONS, FLAG_SECOND_SUMMONS, FLAG_MALREC_BEATEN})
        finale.flags.set_flag(flag);
    finale.flags.write_bits(FLAG_WEST_IDOL, 2, 3);
    finale.flags.write_bits(FLAG_EAST_IDOL, 2, 1);
    finale.flags.write_bits(FLAG_SOUTH_IDOL, 2, 2);
    finale.area = AREA_RITUAL;
    finale.dimensions = {RITUAL_WIDTH, RITUAL_HEIGHT};
    constexpr auto circle = positions::RitualCircle;
    finale.player = {circle.x * TILE, (circle.y + 1) * TILE, NORTH, 0};
    finale.npcs = {};
    finale.npcs.entering = 1;
    finale.selected_quest = QUEST_MADNESS;
    finale.party.members[0].ap = 0;
    finale.party.members[0].experience = 0;
    d.set_state(finale);
    d.prepare_next = true;
    d.frame();
    d.frame();
    require(find_actor(d, NPC_HOODED_FIGURE).assigned_site == circle,
            "Malrec is missing from the marked circle before his last spell");
    d.capture(out / "scenes" / "last-spell.pgm", true);
    d.measure_frames();
    d.tap(BTN_A);
    wait_for_speech(d);
    play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "the dragon never turned on Malrec", out / "scenes" / "dragon");
    d.accept_formation();
    report_frames("last_spell", d);
    d.capture(out / "scenes" / "dragon-battle.pgm", true);
    BattleState fight = d.battle_state();
    require(fight.field == BATTLEFIELD_RITUAL && fight.units[1].large, "dragon arena missing");
    require(fight.units[1].hp == 32 && fight.units[1].ap == 6, "solo dragon must use fixed stats");
    GroveCell cursor{battle_column(fight.units[0].cell), battle_row(fight.units[0].cell)};
    fight.units[0].cell = battle_cell(1, 2);
    d.set_battle(fight);
    d.measure_frames();
    grove_move_cursor(d, cursor, {1, 2});
    d.tap(BTN_A);
    grove_move_cursor(d, cursor, {2, 2});
    d.tap(BTN_A);
    d.wait_for_battle(fight.activations);
    fight = d.battle_state();
    require(fight.activations == 2 && fight.units[1].cell == battle_cell(6, 1),
            "dragon did not prepare its breath");
    d.capture(out / "scenes" / "warning.pgm", true);
    d.tap(BTN_A);
    grove_move_cursor(d, cursor, {2, 1});
    d.tap(BTN_A);
    d.wait_for_battle(fight.activations);
    require(d.battle_state().units[0].hp + 1 == fight.units[0].hp,
            "breath followed the hero off the marked row");
    report_frames("dragon_breath", d);
    // Hit the lower-left quarter. The enrage scene must return to the
    // battle, with the dragon still occupying its original square.
    fight = d.battle_state();
    fight.units[1].cell = battle_cell(3, 0);
    fight.units[1].hp = 17; // One hit above the fixed 16 HP enrage threshold.
    d.set_battle(fight);
    d.tap(BTN_A);
    grove_move_cursor(d, cursor, {3, 1});
    d.capture(out / "scenes" / "dragon-info.pgm", true);
    d.tap(BTN_A);
    wait_for_speech(d);
    read_dialog(d);
    d.wait_for_battle(fight.activations);
    require(d.battle_state().units[1].cell == battle_cell(3, 0),
            "hitting a wing shifted the dragon");
    finish_single_enemy(d, ENEMY_DRAGON);
    d.tap(BTN_A);
    wait_for_speech(d);
    read_dialog(d);
    d.advance(0, 4800000);
    d.tap(BTN_A);
    read_to_question(d);
    require(d.prompt() == DIALOG_OPTIONS, "custody needs a named destination");
    d.capture(out / "scenes" / "custody.pgm");
    d.tap(BTN_A);
    wait_for_speech(d);
    read_dialog(d);
    d.advance(0, 4800000);
    require(d.state().get_flag(FLAG_ABBEY_CUSTODY), "the circle did not break");
    d.frame();
    d.frame();
    d.capture(out / "scenes" / "quiet.pgm");
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"scenes: rubbing, forging, copies, bridge, finale\"}\n";
}

// The two early marks borrow the same stage as Rubbings. The second hands the
// workspace directly to battle before the player can move or open the menu.
static void verify_early_marks(Device& d, fs::path const& out) {
    Game travel = d.state();
    for(FLAG flag : {FLAG_TROUBLE_STARTED, FLAG_CLEARING_DEFEATED,
                     enemy_defeated_flag_at(CLEARING_RAT_SPAWN)})
        travel.flags.set_flag(flag);
    d.set_state(travel);
    d.measure_frames();
    place_player(d, positions::MineMarkingSightRegion.origin, EAST);
    unsigned const mine = play_scene(
        d, [&] { return d.state().get_flag(FLAG_MINE_MARKING_SEEN); },
        "the mine mark did not flash", out / "scenes" / "mine-mark");
    require(mine == 2, "Alden did not notice the burn");
    report_frames("mine_mark_cutscene", d);
    d.advance(0, 16000000);

    travel = d.state();
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_WATCHMAN_STARTED, FLAG_GARRICK_FOUND,
                     FLAG_TOWER_DEFEATED, enemy_defeated_flag_at(TOWER_BAT_SPAWN),
                     FLAG_GARRICK_LEADING, FLAG_GARRICK_AT_RUINS})
        travel.flags.set_flag(flag);
    d.set_state(travel);
    d.measure_frames();
    place_player(d, positions::RuinsSightRegion.origin, EAST);
    wait_for_speech(d);
    unsigned const ruin = play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "Garrick's demonstration did not end", out / "scenes" / "ruin-slime");
    d.wait_for_battle(256, true);
    require(ruin >= 2 && !d.state().get_flag(FLAG_RUINS_SEEN),
            "Garrick left before the slime battle");
    report_frames("ruin_slime_cutscene", d);
}

// The two scenes of the Chains Below, with the fight between them: the cage carries the traveler
// into the mine, the goblins come, and once they are beaten Marit rides up with the traveler. Each
// screen follows the last from black, so the screen fades in once for the fight and once for the
// reunion, and never shows the world in between.
static void verify_chains_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    constexpr TilePos HOIST = positions::QuarryHoist;
    // Counts the times that the screen comes back from black, a tenth of a frame apart.
    unsigned fade_ins = 0;
    bool dark = true;
    auto watch = [&] {
        d.advance(0, 320000);
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        bool const lit = std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; });
        if(lit && dark)
            ++fade_ins;
        dark = !lit;
    };

    Game travel = d.state();
    travel.area = AREA_OUTDOOR;
    travel.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    travel.flags.set_flag(FLAG_CHAINS_STARTED);
    travel.flags.clear_flag(FLAG_CHAINS_CLEAR);
    travel.npcs = {};
    d.set_state(travel);
    place_player(d, {HOIST.area, HOIST.x, (uint8_t)(HOIST.y + 1)}, NORTH);
    d.advance(0, 1600000);
    travel = d.state();
    travel.flags.set_flag(FLAG_CUTSCENE_PENDING);
    d.set_state(travel);
    d.measure_frames();
    unsigned const descent = play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); }, "the descent did not end",
        out / "scenes" / "chains-descent");
    require(descent >= 1, "the descent did not speak");
    report_frames("chains_descent_cutscene", d);
    // The scene ends on black and the fight follows it: one fade in, for the battle. Polling
    // starts as the scene ends, so the screen counts as dark.
    for(unsigned i = 0; i < 600 && !(d.battle_address() && d.battle_phase() == BATTLE_QA_FORMATION);
        ++i)
        watch();
    if(fade_ins != 1)
        std::cerr << "fade ins before the fight: " << fade_ins << '\n';
    require(d.battle_address() && fade_ins == 1,
            "the descent did not lead into the fight with a single fade in");
    d.accept_formation();

    // Win at once: the fight's own rules are the native tests', and what follows it is the point.
    BattleState fight = d.battle_state();
    for(uint8_t i = 1; i < fight.unit_count; ++i)
        fight.units[i].hp = 0;
    fight.ended = true;
    fight.result = BATTLE_VICTORY;
    d.set_battle(fight);
    for(unsigned i = 0; i < 8 && d.battle_phase() != BATTLE_QA_RESULT; ++i)
        d.tap(i & 1 ? BTN_A : BTN_B);
    require(d.battle_phase() == BATTLE_QA_RESULT, "the fight did not end");
    // Release, press and release again, watching from the press on.
    d.advance(0);
    fade_ins = 0;
    dark = false;
    d.measure_frames();
    d.advance(BTN_A, 800000);
    d.advance(0, 320000);
    // The reunion follows the victory from black: one fade in, for the scene, before it speaks.
    for(unsigned i = 0; i < 600 && d.prompt() == DIALOG_CLOSED; ++i)
        watch();
    require(d.prompt() != DIALOG_CLOSED && fade_ins == 1,
            "the victory did not lead into the reunion with a single fade in");
    unsigned const reunion = play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); }, "the reunion did not end",
        out / "scenes" / "chains-reunion");
    require(reunion >= 1, "the reunion did not speak");
    require(d.state().get_flag(FLAG_CHAINS_CLEAR), "the goblins were not beaten");
    report_frames("chains_reunion_cutscene", d);
}

// The Hungry Mirror on the device: the glass of the abandoned house carries the traveler into the
// room of mirrors, whose beams are the costliest tile pass of any puzzle room, the last turn lights
// both crystals, and the girl steps out of the glass when the traveler walks out. The native tests
// hold the puzzle's rules; this shows the frames and the hand-offs.
// Malrec's practice sessions, several in a row, so that several mishaps play: each takes the
// screen when the countdown ends, keeps its frames, brings the beaten creatures back, and returns
// to the traveler where they stood.
static void verify_practice_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    constexpr FLAG rats = enemy_defeated_flag_at(CAMP_RATS_SPAWN);
    for(unsigned session = 0; session < 4; ++session) {
        Game beaten = d.state();
        beaten.flags.set_flag(rats);
        beaten.practice_timer = 1;
        d.set_state(beaten);
        d.measure_frames();
        unsigned const lines = play_scene(
            d, [&] { return !d.state().get_flag(rats) && d.prompt() == DIALOG_CLOSED; },
            "the session did not end", out / "scenes" / ("practice-" + std::to_string(session)));
        d.advance(0, 4800000);
        unsigned const serial = d.serial();
        d.advance(0, 3200000);
        Game const after = d.state();
        require(lines >= 3 && after.area == beaten.area && after.player.x == beaten.player.x &&
                    after.player.y == beaten.player.y && !after.practice_timer &&
                    d.serial() != serial,
                "exploration did not go on where it was after the session");
        report_frames("practice_cutscene", d);
    }
}

static void verify_mirror_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    constexpr TilePos GLASS = positions::AbandonedHouseMirror;
    constexpr TilePos TURN = positions::MirrorRoomMirrorE;
    Game g = d.state();
    g.flags.set_flag(FLAG_MIRROR_STARTED);
    d.set_state(g);
    enter_house(d, positions::AbandonedHouseDoor);

    // Facing the glass, press A: the glass speaks, and the traveler is carried in.
    place_player(d, {GLASS.area, GLASS.x, (uint8_t)(GLASS.y + 1)}, NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    require(read_dialog(d) >= 1, "the glass did not speak");
    d.advance(0, 4800000);
    Game const inside = d.state();
    require(inside.area == AREA_MIRROR_ROOM && !inside.get_flag(FLAG_MIRROR_SOLVED) &&
                inside.player.x == positions::MirrorRoomSpawn.x * TILE &&
                inside.player.y == positions::MirrorRoomSpawn.y * TILE,
            "the glass did not carry the traveler to the room's arch");
    d.capture(out / "mirror-room-entry.pgm");

    // The last turn: the room stands one turn short of the solving arrangement (the mirrors B to D
    // turned, and all three plates down), and the splitter's second beam is on the fifth mirror.
    g = d.state();
    g.transient_bits.write_bits(0, 8, 0xEE);
    d.set_state(g);
    place_player(d, {TURN.area, TURN.x, (uint8_t)(TURN.y - 1)}, SOUTH);
    d.advance(0, 1600000);
    require(!d.state().get_flag(FLAG_MIRROR_SOLVED), "the room was solved before the last turn");
    d.capture(out / "mirror-room-last-turn.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    d.advance(0, 1600000);
    require(d.state().get_flag(FLAG_MIRROR_SOLVED) &&
                d.state().transient_bits.read_bits(0, 8) == 0xFE,
            "the last turn did not light both crystals");
    d.capture(out / "mirror-room-solved.pgm");
    report_frames("mirror_room_solving_turn", d);

    // The room with its longest beams in view, walked in every direction.
    summary("mirror_room_east", d, 80, BTN_RIGHT);
    summary("mirror_room_south", d, 48, BTN_DOWN);
    summary("mirror_room_west", d, 80, BTN_LEFT);
    summary("mirror_room_north", d, 48, BTN_UP);

    // Out through the arch, and the girl steps out of the glass.
    leave_house(d, positions::MirrorRoomExit);
    require(d.state().area == AREA_VILLAGE_INTERIORS && d.state().get_flag(FLAG_MIRROR_SOLVED),
            "the arch did not lead back to the house");
    d.measure_frames();
    unsigned const lines = play_scene(
        d,
        [&] {
            return d.state().get_flag(FLAG_MIRROR_SOLVED) &&
                   !d.state().get_flag(FLAG_CUTSCENE_PENDING) && d.prompt() == DIALOG_CLOSED;
        },
        "the girl's scene did not end", out / "scenes" / "mirror-girl");
    require(lines >= 1 && !d.state().get_flag(FLAG_MIRROR_REPORTED),
            "the girl did not speak, or the quest was reported before Petra heard of it");
    report_frames("mirror_girl_cutscene", d);
}

// The Moon Hunt on the device: the pennant warns, the wolves stand over the trader beside his
// wagon, and he calls out as the traveler comes near. Nothing else starts until the traveler says
// yes to him. The scene then ends on black, and the fight follows it from there with one fade in.
static void verify_moon_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    constexpr TilePos ROAD = positions::MoonRoadNorth;
    constexpr TilePos PENNANT = positions::MoonPennant, DUNN = positions::MoonTrader;
    unsigned fade_ins = 0;
    bool dark = true;
    auto watch = [&] {
        d.advance(0, 320000);
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        bool const lit = std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; });
        if(lit && dark)
            ++fade_ins;
        dark = !lit;
    };

    Game travel = d.state();
    travel.area = AREA_OUTDOOR;
    travel.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    travel.flags.set_flag(FLAG_TROUBLE_REPORTED);
    travel.npcs = {};
    d.set_state(travel);
    place_player(d, {PENNANT.area, (uint8_t)(PENNANT.x - 1), PENNANT.y}, EAST);
    d.advance(0, 1600000);
    require(d.prompt() == DIALOG_CLOSED, "the trader called out before the wagon was near");
    d.tap(BTN_A);
    d.wait_for_prompt();
    d.capture(out / "moon-pennant.pgm");
    require(read_dialog(d) == 1, "the pennant did not warn of the paw prints");

    // Walk south until the road comes near the wagon. Dunn calls out, and nothing else starts.
    place_player(d, {ROAD.area, (uint8_t)(ROAD.x - 1), (uint8_t)(ROAD.y - 2)}, SOUTH);
    d.advance(0, 1600000);
    d.capture(out / "moon-road.pgm");
    d.measure_frames();
    for(unsigned frames = 0; frames < 12 * TILE && d.prompt() == DIALOG_CLOSED; ++frames)
        d.advance(BTN_DOWN, 320000);
    require(d.prompt() != DIALOG_CLOSED, "walking down the road did not bring a shout");
    d.wait_for_prompt();
    d.capture(out / "moon-shout.pgm");
    read_dialog(d);
    require(!d.state().get_flag(FLAG_CUTSCENE_PENDING) && !d.battle_address(),
            "the shout started the wagon scene");

    // From the road, the whole camp is on the screen: the wagon, its trader, and the wolves.
    place_player(d, {ROAD.area, (uint8_t)(ROAD.x - 1), DUNN.y}, EAST);
    d.advance(0, 32000000);
    d.capture(out / "moon-camp.pgm");
    // The wolves prowl, so the budget is held at its worst: a full party beside the camp.
    auto const alone = d.state().party;
    add_companions(d);
    place_player(d, {ROAD.area, (uint8_t)(ROAD.x - 1), (uint8_t)(ROAD.y + 1)}, SOUTH);
    // Companions added here start off the map, and walk in from the edge of the view.
    d.advance(0, 32000000);
    d.capture(out / "moon-approach.pgm");
    summary("moon_wagon_south", d, 48, BTN_DOWN);
    summary("moon_wagon_north", d, 48, BTN_UP);
    place_player(d, {DUNN.area, (uint8_t)(DUNN.x - 1), DUNN.y}, EAST);
    d.advance(0, 1600000);
    summary("moon_camp_idle", d, 160);
    d.capture(out / "moon-prowl.pgm");
    travel = d.state();
    travel.party = alone;
    travel.npcs = {};
    d.set_state(travel);
    d.advance(0, 1600000);

    // A no leaves them walking. A yes plays the scene.
    for(bool accept : {false, true}) {
        place_player(d, {DUNN.area, (uint8_t)(DUNN.x - 1), DUNN.y}, EAST);
        d.advance(0, 1600000);
        d.tap(BTN_A);
        read_to_question(d);
        d.capture(out / "moon-ask.pgm");
        d.tap(accept ? BTN_A : BTN_B);
        d.advance(0, 1600000);
        if(accept)
            d.wait_for_prompt();
        read_dialog(d);
        require(d.state().get_flag(FLAG_CUTSCENE_PENDING) == accept,
                "the answer to the trader did not decide the scene");
    }
    d.measure_frames();
    play_scene(
        d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); },
        "the wagon scene did not end", out / "scenes" / "moon-wagon");
    report_frames("moon_wagon_cutscene", d);
    require(!d.state().get_flag(FLAG_MOON_STARTED), "the quest began before the fight");

    // The scene ends on black, and the fight follows: one fade in, for the battle.
    for(unsigned i = 0; i < 600 && !(d.battle_address() && d.battle_phase() == BATTLE_QA_FORMATION);
        ++i)
        watch();
    if(fade_ins != 1)
        std::cerr << "fade ins before the fight: " << fade_ins << '\n';
    require(d.battle_address() && fade_ins == 1,
            "the wagon scene did not lead into the fight with a single fade in");
    d.accept_formation();

    // Win at once: the fight's own rules are the native tests', and what follows it is the point.
    BattleState fight = d.battle_state();
    for(uint8_t i = 1; i < fight.unit_count; ++i)
        fight.units[i].hp = 0;
    fight.ended = true;
    fight.result = BATTLE_VICTORY;
    d.set_battle(fight);
    for(unsigned i = 0; i < 8 && d.battle_phase() != BATTLE_QA_RESULT; ++i)
        d.tap(i & 1 ? BTN_A : BTN_B);
    require(d.battle_phase() == BATTLE_QA_RESULT, "the fight did not end");
    d.advance(0);
    d.advance(BTN_A, 800000);
    d.advance(0, 4800000);
    Game const won = d.state();
    require(!d.battle_address() && won.area == AREA_OUTDOOR && won.get_flag(FLAG_MOON_CLEAR) &&
                !won.get_flag(FLAG_MOON_REPORTED) && !won.get_flag(FLAG_CUTSCENE_PENDING),
            "the victory did not return to the road with the wolves beaten");

    // The traveler never heard of the trouble from Isolde: the quest starts now that the road is
    // quiet, and its notice offers to track it.
    require(won.get_flag(FLAG_MOON_STARTED), "the victory did not start the quest");
    d.capture(out / "moon-notice.pgm");
    d.tap(BTN_A);
    require(d.state().selected_quest == QUEST_MOON_HUNT,
            "the quest notice did not offer to track the quest");
    // The road with the wagon and its trader in view, and no wolves.
    place_player(d, {ROAD.area, (uint8_t)(ROAD.x - 1), (uint8_t)(ROAD.y + 1)}, SOUTH);
    d.advance(0, 1600000);
    d.capture(out / "moon-trader.pgm");
}

// The One That Got Away and The Briar Queen on the device. A conversation sets each scene pending:
// Tessa's is held for real, and for the river's scenes the flag is set directly. A scene plays from
// the exploration loop, and one that leads to a fight ends on black, with the fight following it
// from there with one fade in. The scenes' frames are measured.
static void verify_lowland_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");

    struct Site {
        char const* name;
        TilePos stand;
        DIRECTION facing;
        FLAG started, clear;
        // The road that the traveler takes from the site: a step off it, and then the walk.
        uint8_t step_off, leave;
    };

    unsigned fade_ins = 0;
    bool dark = true;
    auto watch = [&] {
        d.advance(0, 320000);
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        bool const lit = std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; });
        if(lit && dark)
            ++fade_ins;
        dark = !lit;
    };

    // The One That Got Away's trail: the bite beside Hamlin and Piers's account beside the bench.
    // Both play from the exploration loop and end on the world, with no fight.
    auto trail_scene = [&](char const* name, TilePos stand, DIRECTION facing, bool taken) {
        Game travel = d.state();
        travel.area = AREA_OUTDOOR;
        travel.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
        travel.flags.set_flag(FLAG_TROUBLE_REPORTED);
        travel.npcs = {};
        d.set_state(travel);
        place_player(d, stand, facing);
        d.advance(0, 1600000);
        Game asked = d.state();
        if(taken)
            asked.flags.set_flag(FLAG_FORD_STARTED);
        asked.flags.set_flag(FLAG_CUTSCENE_PENDING);
        d.set_state(asked);
        d.measure_frames();
        unsigned const lines = play_scene(
            d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); }, "the scene did not end",
            out / "scenes" / name);
        require(lines >= 1, "nobody spoke in the scene");
        report_frames((std::string(name) + "_cutscene").c_str(), d);
        d.advance(0, 4800000);
    };
    trail_scene("ford-bite",
                {positions::HamlinBank.area, (uint8_t)(positions::HamlinBank.x + 1),
                 positions::HamlinBank.y},
                WEST, false);
    require(d.state().get_flag(FLAG_FORD_STARTED), "the bite did not start the quest");
    // The start notice comes up at Hamlin's side once the scene is over.
    d.capture(out / "ford-bite-after.pgm");
    d.tap(BTN_A);
    require(d.state().selected_quest == QUEST_SERPENT_FORD,
            "the quest notice did not offer to track the quest");
    trail_scene(
        "ford-witness",
        {positions::FordBench.area, (uint8_t)(positions::FordBench.x + 1), positions::FordBench.y},
        WEST, true);
    require(d.state().get_flag(FLAG_FORD_LOCATED), "Piers did not mark the rod");
    d.capture(out / "ford-witness-after.pgm");

    for(Site const& site : {Site{"ford",
                                 {positions::FordRock.area, positions::FordRock.x,
                                  (uint8_t)(positions::FordRock.y + 1)},
                                 NORTH,
                                 FLAG_FORD_STARTED,
                                 FLAG_FORD_CLEAR,
                                 BTN_DOWN,
                                 BTN_LEFT},
                            Site{"briar",
                                 {positions::TessaPost.area, (uint8_t)(positions::TessaPost.x + 1),
                                  positions::TessaPost.y},
                                 WEST,
                                 FLAG_BRIAR_STARTED,
                                 FLAG_BRIAR_CLEAR,
                                 0,
                                 BTN_DOWN}}) {
        std::string const name = site.name;
        Game travel = d.state();
        travel.area = AREA_OUTDOOR;
        travel.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
        travel.flags.set_flag(FLAG_TROUBLE_REPORTED);
        travel.npcs = {};
        d.set_state(travel);
        place_player(d, site.stand, site.facing);
        d.advance(0, 1600000);
        require(!d.state().get_flag(FLAG_CUTSCENE_PENDING),
                "a scene began before the traveler had said yes");
        d.capture(out / (name + "-site.pgm"));
        if(site.clear == FLAG_FORD_CLEAR) {
            // The float, the rod and the boat are in view on the river.
            d.measure_frames();
            for(unsigned i = 0; i < 16; ++i)
                d.frame();
            report_frames("ford_trail", d);
            // The rod from the causeway's rock, and the float by the bridge from the bank: the
            // places that each is examined from.
            Game const here = d.state();
            place_player(d, positions::FordRock, NORTH);
            d.advance(0, 1600000);
            d.capture(out / "ford-rod-in-the-river.pgm");
            place_player(d,
                         {positions::FordFloat.area, positions::FordFloat.x,
                          (uint8_t)(positions::FordFloat.y - 1)},
                         SOUTH);
            d.advance(0, 1600000);
            d.capture(out / "ford-float.pgm");
            d.set_state(here);
            place_player(d, site.stand, site.facing);
            d.advance(0, 1600000);
        }

        if(site.clear == FLAG_BRIAR_CLEAR) {
            // Tessa is answered in her own conversation: the quest starts at her side, and its
            // notice is closed before the scene begins.
            d.tap(BTN_A);
            read_to_question(d);
            d.tap(BTN_A);
            read_dialog(d);
            d.advance(0, 4800000);
            require(d.state().get_flag(site.started) && d.state().get_flag(FLAG_CUTSCENE_PENDING),
                    "Tessa's yes did not start the quest and ask for the scene");
            d.capture(out / "briar-notice.pgm");
            d.tap(BTN_A);
            require(d.state().selected_quest == QUEST_BRIAR_QUEEN,
                    "the quest notice did not offer to track the quest");
        } else {
            Game asked = d.state();
            asked.flags.set_flag(site.started);
            asked.flags.set_flag(FLAG_CUTSCENE_PENDING);
            d.set_state(asked);
        }
        d.measure_frames();
        unsigned const lines = play_scene(
            d, [&] { return !d.state().get_flag(FLAG_CUTSCENE_PENDING); }, "the scene did not end",
            out / "scenes" / name);
        require(lines >= 1, "nobody spoke in the scene");
        report_frames((name + "_cutscene").c_str(), d);

        // The scene ends on black, and the fight follows: one fade in, for the battle.
        fade_ins = 0;
        dark = true;
        for(unsigned i = 0;
            i < 600 && !(d.battle_address() && d.battle_phase() == BATTLE_QA_FORMATION); ++i)
            watch();
        if(fade_ins != 1)
            std::cerr << "fade ins before the fight: " << fade_ins << '\n';
        require(d.battle_address() && fade_ins == 1,
                "the scene did not lead into the fight with a single fade in");
        d.accept_formation();

        BattleState fight = d.battle_state();
        for(uint8_t i = 1; i < fight.unit_count; ++i)
            fight.units[i].hp = 0;
        fight.ended = true;
        fight.result = BATTLE_VICTORY;
        d.set_battle(fight);
        for(unsigned i = 0; i < 8 && d.battle_phase() != BATTLE_QA_RESULT; ++i)
            d.tap(i & 1 ? BTN_A : BTN_B);
        require(d.battle_phase() == BATTLE_QA_RESULT, "the fight did not end");
        d.advance(0);
        d.advance(BTN_A, 800000);
        d.advance(0, 4800000);
        if(site.clear == FLAG_FORD_CLEAR) {
            require(d.prompt() != DIALOG_CLOSED, "the rod was not handed back");
            d.capture(out / "ford-rod.pgm");
            read_dialog(d);
            d.advance(0, 4800000);
        }
        Game const won = d.state();
        require(!d.battle_address() && won.area == AREA_OUTDOOR && won.get_flag(site.clear) &&
                    !won.get_flag(FLAG_CUTSCENE_PENDING),
                "the victory did not return to the world with the creatures beaten");
        d.capture(out / (name + "-after.pgm"));
        for(unsigned i = 0; site.step_off && i < 16; ++i)
            d.frame(site.step_off);
        summary((name + "_after").c_str(), d, 48, site.leave);
    }
}

// The Bell of the Dead on the device, with the sound on and then with it off. A conversation or a
// knock sets the scene pending, and here the flag is set directly: the scene plays on the
// exploration loop and ends on black, the fight follows with one fade in, and the farewell follows
// the fight from black with one more. The scene's cost is measured. With the sound off, set on the
// Audio screen, the audio hardware must never run, and the scene must run just the same: it shows
// the bell, the ghost and the guard.
static void verify_graveyard_scenes(Device& d, fs::path const& out) {
    fs::create_directories(out / "scenes");
    constexpr TilePos GRAVE = positions::OldestGrave;

    unsigned fade_ins = 0;
    bool dark = true;
    auto watch = [&] {
        d.advance(0, 320000);
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        bool const lit = std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; });
        if(lit && dark)
            ++fade_ins;
        dark = !lit;
    };
    auto pending = [&] { return d.state().get_flag(FLAG_CUTSCENE_PENDING); };

    for(bool muted : {false, true}) {
        std::string const name = muted ? "bell-muted" : "bell";
        // The first pass is the traveler whom Cuthbert has asked, and the second one knocks
        // unasked: both ways in reach the same scene.
        // Sound off is the player's own setting, made on the Audio screen: its first item turns the
        // audio hardware off, and the guest then starts nothing.
        if(muted) {
            open_audio(d);
            d.tap(BTN_A);
            d.tap(BTN_B);
            d.frame();
            require(d.state().options.disabled && !d.music_enabled(),
                    "the Audio screen did not turn the sound off");
        }
        Game travel = d.state();
        travel.area = AREA_OUTDOOR;
        travel.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
        travel.flags.set_flag(FLAG_TROUBLE_REPORTED);
        for(FLAG flag : {FLAG_BELL_STARTED, FLAG_BELL_CLEAR, FLAG_BELL_REPORTED})
            travel.flags.clear_flag(flag);
        if(!muted)
            travel.flags.set_flag(FLAG_BELL_STARTED);
        travel.npcs = {};
        d.set_state(travel);
        place_player(d, {GRAVE.area, GRAVE.x, (uint8_t)(GRAVE.y + 1)}, NORTH);
        d.advance(0, 1600000);
        require(!pending(), "a scene began before the traveler had knocked");
        d.capture(out / (name + "-grave.pgm"));

        travel = d.state();
        travel.flags.set_flag(FLAG_CUTSCENE_PENDING);
        d.set_state(travel);
        // An effect of the last pass may still be sounding. The listening starts from silence.
        wait_for_quiet_sfx(d);
        d.sfx_heard = d.audio_on = false;
        d.measure_frames();
        unsigned const scene = play_scene(
            d, [&] { return !pending(); }, "the scene at the grave did not end",
            out / "scenes" / name);
        require(scene >= 2, "Ambrose did not speak in the scene");
        report_frames(muted ? "bell_muted_cutscene" : "bell_cutscene", d);
        require(d.state().get_flag(FLAG_BELL_STARTED) == !muted,
                "the scene changed whether the quest had started");

        // The scene ends on black, and the fight follows: one fade in, for the battle.
        fade_ins = 0;
        dark = true;
        for(unsigned i = 0;
            i < 600 && !(d.battle_address() && d.battle_phase() == BATTLE_QA_FORMATION); ++i)
            watch();
        if(fade_ins != 1)
            std::cerr << "fade ins before the fight: " << fade_ins << '\n';
        require(d.battle_address() && fade_ins == 1,
                "the scene did not lead into the fight with a single fade in");
        d.accept_formation();
        BattleState fight = d.battle_state();
        require(fight.unit_count >= 4, "the honor guard did not take the field");
        for(uint8_t i = 1; i < fight.unit_count; ++i)
            fight.units[i].hp = 0;
        fight.ended = true;
        fight.result = BATTLE_VICTORY;
        d.set_battle(fight);
        for(unsigned i = 0; i < 8 && d.battle_phase() != BATTLE_QA_RESULT; ++i)
            d.tap(i & 1 ? BTN_A : BTN_B);
        require(d.battle_phase() == BATTLE_QA_RESULT, "the fight did not end");

        // The farewell follows the victory from black: one fade in, for the scene, and nobody
        // speaks before it. The world is not shown in between.
        d.advance(0);
        fade_ins = 0;
        dark = false;
        d.measure_frames();
        d.advance(BTN_A, 800000);
        d.advance(0, 320000);
        for(unsigned i = 0; i < 1200 && d.prompt() == DIALOG_CLOSED; ++i)
            watch();
        require(d.prompt() != DIALOG_CLOSED && fade_ins == 1,
                "the victory did not lead into the farewell with a single fade in");
        unsigned const farewell = play_scene(
            d, [&] { return !pending(); }, "the farewell did not end",
            out / "scenes" / (name + "-farewell"));
        require(farewell >= 1, "Ambrose did not speak in the farewell");
        report_frames(muted ? "bell_muted_farewell" : "bell_farewell", d);
        d.advance(0, 4800000);
        Game const won = d.state();
        require(!d.battle_address() && won.area == AREA_OUTDOOR && won.get_flag(FLAG_BELL_CLEAR) &&
                    !won.get_flag(FLAG_CUTSCENE_PENDING),
                "the victory did not return to the world with the honor guard beaten");
        // The traveler who knocked unasked is started on the quest now that the graveyard is
        // quiet, and the notice offers to track it.
        if(muted) {
            require(won.get_flag(FLAG_BELL_STARTED), "the farewell did not start the quest");
            d.capture(out / (name + "-notice.pgm"));
            d.tap(BTN_A);
            require(d.state().selected_quest == QUEST_BELL_DEAD,
                    "the quest notice did not offer to track the quest");
            d.advance(0, 1600000);
        }
        d.capture(out / (name + "-after.pgm"));

        // Sound on, the bell and the steps are heard. Sound off, the audio hardware never runs
        // from the grave to the farewell, and the scene was just as long.
        if(muted)
            require(!d.audio_on, "the audio hardware ran with the sound disabled");
        else
            require(d.sfx_heard && d.audio_on, "no effect played in the scene with the sound on");
        summary((name + "_after").c_str(), d, 48, BTN_DOWN);
    }

    // The places that the quest adds, with the whole party in tow and the stone guardian fallen, as
    // the lowland creatures need: the graveyard with Ambrose, the garden path with its ghost, and
    // the workshop and the infirmary with their brothers.
    add_companions(d);
    Game party = d.state();
    party.flags.set_flag(enemy_defeated_flag_at(STONE_GUARDIAN_SPAWN));
    for(FLAG flag : {FLAG_BELL_STARTED, FLAG_BELL_CLEAR, FLAG_BELL_REPORTED})
        party.flags.set_flag(flag);
    party.npcs = {};
    d.set_state(party);

    place_player(d, {GRAVE.area, (uint8_t)(GRAVE.x + 4), (uint8_t)(GRAVE.y - 1)}, WEST);
    d.advance(0, 48000000); // The companions catch up.
    require(find_actor(d, NPC_AMBROSE).id == NPC_AMBROSE, "Ambrose is not at the graves");
    summary("graveyard_with_three_companions", d, 3 * TILE, BTN_LEFT);

    constexpr TilePos ghost = positions::GardenGhost;
    place_player(d, {ghost.area, (uint8_t)(ghost.x - 9), ghost.y}, EAST);
    d.advance(0, 48000000);
    summary("garden_path_with_three_companions", d, 5 * TILE, BTN_RIGHT);
    require(!d.battle_address(), "the garden ghost caught the traveler on the path");

    enter_house(d, positions::WorkshopDoor, AREA_ABBEY_INTERIORS);
    require(find_actor(d, NPC_JEROME).id == NPC_JEROME, "Jerome is not at the workshop table");
    summary("workshop_with_three_companions", d, 3 * TILE, BTN_UP);
    leave_house(d, positions::WorkshopExit);

    enter_house(d, positions::InfirmaryDoor, AREA_ABBEY_INTERIORS);
    require(find_actor(d, NPC_CUTHBERT).id == NPC_CUTHBERT &&
                find_actor(d, NPC_WILFRID).id == NPC_WILFRID,
            "Cuthbert and Wilfrid are not both in the infirmary");
    summary("infirmary_with_three_companions", d, 3 * TILE, BTN_UP);
}

// Scenes that lead into fights and fights that lead into scenes, with one fade between them.
struct SceneHandoffs {
    Device& d;
    fs::path const& out;
    unsigned fade_ins = 0;
    bool dark = true;

    SceneHandoffs(Device& device, fs::path const& directory) : d(device), out(directory) {
        fs::create_directories(out / "scenes");
    }

    bool pending() const {
        return d.state().get_flag(FLAG_CUTSCENE_PENDING);
    }

    void watch() {
        d.advance(0, 320000);
        d.ab->advance(0);
        auto const& pixels = d.ab->peripherals.display.filtered_pixels;
        bool const lit = std::any_of(pixels.begin(), pixels.end(), [](auto p) { return p != 0; });
        if(lit && dark)
            ++fade_ins;
        dark = !lit;
    }

    // A scene that ends on black leads into its fight with one fade in, for the battle.
    void fight_follows(char const* what) {
        fade_ins = 0;
        dark = true;
        for(unsigned i = 0;
            i < 600 && !(d.battle_address() && d.battle_phase() == BATTLE_QA_FORMATION); ++i)
            watch();
        if(fade_ins != 1)
            std::cerr << "fade ins before the fight: " << fade_ins << '\n';
        require(d.battle_address() && fade_ins == 1, what);
        d.accept_formation();
    }

    // The party wins the fight outright, and the result is acknowledged.
    void win_fight() {
        BattleState fight = d.battle_state();
        for(uint8_t i = 0; i < fight.unit_count; ++i)
            if(fight.units[i].team == BATTLE_ENEMY)
                fight.units[i].hp = 0;
        fight.ended = true;
        fight.result = BATTLE_VICTORY;
        d.set_battle(fight);
        for(unsigned i = 0; i < 8 && d.battle_phase() != BATTLE_QA_RESULT; ++i)
            d.tap(i & 1 ? BTN_A : BTN_B);
        require(d.battle_phase() == BATTLE_QA_RESULT, "the fight did not end");
    }

    // The scene that follows a victory begins from black with one fade in, and nobody speaks first.
    void scene_follows(char const* name, char const* fade_message, char const* end_message) {
        d.advance(0);
        fade_ins = 0;
        dark = false;
        d.measure_frames();
        d.advance(BTN_A, 800000);
        d.advance(0, 320000);
        for(unsigned i = 0; i < 1200 && d.prompt() == DIALOG_CLOSED; ++i)
            watch();
        require(d.prompt() != DIALOG_CLOSED && fade_ins == 1, fade_message);
        play_scene(d, [&] { return !pending(); }, end_message, out / "scenes" / name);
        report_frames(name, d);
        d.advance(0, 4800000);
    }
};

// The three quests that the giant's fall opens, on the device: the armor's bout and the scene after
// it in the gatehouse, the bakery's scene, the shaken clocks and the restoring scene in the
// clockmaker's shop, and the fog, the fight and the farewell on the headland. Each is set pending
// as the conversation or the handler would, and the world around them is walked with the whole
// party in tow.
static void verify_gatehouse_scenes(Device& d, fs::path const& out) {
    SceneHandoffs handoffs(d, out);
    auto pending = [&] { return handoffs.pending(); };
    auto fight_follows = [&](char const* what) { handoffs.fight_follows(what); };
    auto win_fight = [&] { handoffs.win_fight(); };
    auto scene_follows = [&](char const* name, char const* fade_message, char const* end_message) {
        handoffs.scene_follows(name, fade_message, end_message);
    };

    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);

    // The gatehouse: the door opens, the armor answers, the bout is fought and won, and the armor
    // falls quiet.
    Game knight = d.state();
    knight.flags.set_flag(FLAG_KNIGHT_STARTED);
    d.set_state(knight);
    enter_house(d, positions::GatehouseDoor, AREA_STONEHAVEN_INTERIORS);
    require(find_actor(d, NPC_MAUD).id == NPC_MAUD, "Maud is not in the gate hall");
    d.capture(out / "gatehouse-hall.pgm");
    constexpr TilePos STAND = positions::ArmorStand;
    place_player(d, {STAND.area, STAND.x, (uint8_t)(STAND.y + 1)}, NORTH);
    d.advance(0, 1600000);
    require(!pending(), "a scene began before the traveler had answered the armor");
    knight = d.state();
    knight.flags.set_flag(FLAG_CUTSCENE_PENDING);
    d.set_state(knight);
    d.measure_frames();
    play_scene(
        d, [&] { return !pending(); }, "the armor's scene did not end", out / "scenes" / "knight");
    report_frames("knight_cutscene", d);
    fight_follows("the armor's scene did not lead into the bout with a single fade in");
    require(d.battle_state().unit_count >= 2, "the bout did not take the field");
    win_fight();
    scene_follows("knight_down",
                  "the bout did not lead into the scene after it with a single fade in",
                  "the scene after the bout did not end");
    require(!d.battle_address() && d.state().get_flag(FLAG_KNIGHT_CLEAR) &&
                d.state().area == AREA_STONEHAVEN_INTERIORS,
            "the bout did not return to the gate hall with the armor beaten");
    d.capture(out / "knight-after.pgm");

    // The hall with the whole party, Maud at her post and Dara at the gate once she is thanked.
    add_companions(d);
    Game thanked = d.state();
    thanked.flags.set_flag(FLAG_KNIGHT_REPORTED);
    thanked.npcs = {};
    d.set_state(thanked);
    place_player(d, {STAND.area, (uint8_t)(STAND.x + 3), (uint8_t)(STAND.y + 4)}, NORTH);
    d.advance(0, 48000000);
    summary("gatehouse_with_three_companions", d, 3 * TILE, BTN_LEFT);

    // The bakery: Hesper caught in the middle of a word, and the imp that runs out past the
    // traveler.
    leave_house(d, positions::GatehouseExit);
    Game bakery = d.state();
    bakery.party.count = 1;
    bakery.npcs = {};
    d.set_state(bakery);
    enter_house(d, positions::BakerDoor, AREA_STONEHAVEN_INTERIORS);
    require(find_actor(d, NPC_HESPER).id == NPC_HESPER, "Hesper is not at her oven");
    constexpr TilePos HESPER = positions::HesperBakery;
    place_player(d, {HESPER.area, HESPER.x, (uint8_t)(HESPER.y + 1)}, NORTH);
    d.advance(0, 1600000);
    require(!pending(), "a scene began before the traveler had spoken to Hesper");
    d.capture(out / "bakery-stopped.pgm");
    Game spoken = d.state();
    spoken.flags.set_flag(FLAG_CUTSCENE_PENDING);
    d.set_state(spoken);
    d.measure_frames();
    play_scene(
        d, [&] { return !pending(); }, "the bakery's scene did not end", out / "scenes" / "hour");
    report_frames("hour_cutscene", d);
    require(d.state().get_flag(FLAG_HOUR_STARTED), "the bakery's scene did not start the quest");
    // The scene started the quest, and its notice waits for the traveler.
    d.advance(0, 3200000);
    d.tap(BTN_A);
    require(d.state().selected_quest == QUEST_STOLEN_HOUR,
            "the quest notice did not offer to track the quest");

    // The clockmaker's wall, shaken: the cousin falls out, the fight is won, and the hour is out.
    leave_house(d, positions::BakerExit);
    enter_house(d, positions::ClockmakerDoor, AREA_STONEHAVEN_INTERIORS);
    constexpr TilePos BENCH = positions::CorinBench;
    place_player(d, {BENCH.area, (uint8_t)(BENCH.x + 2), (uint8_t)(BENCH.y + 1)}, NORTH);
    d.advance(0, 1600000);
    require(!pending(), "a scene began before the traveler had shaken the wall");
    Game shaken = d.state();
    shaken.flags.set_flag(FLAG_HOUR_KEY);
    shaken.flags.set_flag(FLAG_CUTSCENE_PENDING);
    d.set_state(shaken);
    d.measure_frames();
    play_scene(
        d, [&] { return d.battle_address() || !pending(); }, "the shaken wall's scene did not end",
        out / "scenes" / "hour-fight");
    report_frames("hour_fight_cutscene", d);
    fight_follows("the shaken wall did not lead into the fight with a single fade in");
    win_fight();
    scene_follows("hour_restored",
                  "the fight did not lead into the restoring scene with one fade in",
                  "the restoring scene did not end");
    require(!d.battle_address() && d.state().get_flag(FLAG_HOUR_CLEAR),
            "the fight did not return to the world with the hour out");
    d.capture(out / "hour-after.pgm");

    // On the headland, call for the mail at the stump. Just approaching it is safe.
    leave_house(d, positions::ClockmakerExit);
    Game coast = d.state();
    coast.flags.set_flag(FLAG_SHIP_STARTED);
    coast.flags.set_flag(FLAG_SHIP_SIGNAL);
    coast.npcs = {};
    d.set_state(coast);
    constexpr TilePos STUMP = positions::ShipCompass;
    place_player(d, {STUMP.area, (uint8_t)(STUMP.x - 1), STUMP.y}, EAST);
    d.advance(0, 1600000);
    require(!pending(), "the fog came in before the signal");
    d.measure_frames();
    d.tap(BTN_A);
    read_to_question(d);
    require(d.prompt() == DIALOG_OPTIONS, "the stump did not offer the signals");
    d.capture(out / "ship-signal.pgm");
    d.tap(BTN_DOWN);
    d.tap(BTN_A);
    require(pending(), "the mail signal did not summon the crew");
    play_scene(
        d, [&] { return d.battle_address() || !pending(); }, "the fog's scene did not end",
        out / "scenes" / "ship");
    report_frames("ship_cutscene", d);
    fight_follows("the fog did not lead into the crew's fight with a single fade in");
    require(d.battle_state().unit_count >= 4, "the ghost captain's crew did not take the field");
    win_fight();
    scene_follows("ship_farewell", "the fight did not lead into the farewell with a single fade in",
                  "the farewell did not end");
    require(!d.battle_address() && d.state().get_flag(FLAG_SHIP_CLEAR),
            "the fight did not return to the shore with the crew beaten");
    d.capture(out / "ship-after.pgm");

    // The path and the hut with the whole party, the crew gone.
    add_companions(d);
    Game path = d.state();
    path.npcs = {};
    d.set_state(path);
    constexpr TilePos HUT = positions::HutDoor;
    place_player(d, {HUT.area, (uint8_t)(HUT.x + 1), (uint8_t)(HUT.y + 1)}, EAST);
    d.advance(0, 48000000);
    summary("headland_path_with_three_companions", d, 6 * TILE, BTN_RIGHT);
    enter_house(d, HUT);
    summary("hut_with_three_companions", d, 3 * TILE, BTN_UP);
}

// The Vanishing Act on the device: its six scenes with the hand-offs to their fights, and its
// boards with the whole party in tow, each with a hat taken and a scarecrow pushed. The native
// tests hold the quest's rules and play every board; this shows the frames and the pictures.
static void verify_vanishing_scenes(Device& d, fs::path const& out) {
    SceneHandoffs handoffs(d, out);
    auto ended = [&] { return !handoffs.pending() && d.prompt() == DIALOG_CLOSED; };
    auto tell = [&](std::initializer_list<FLAG> flags) {
        Game g = d.state();
        for(FLAG flag : flags)
            g.flags.set_flag(flag);
        d.set_state(g);
    };
    auto walk_in = [&](TilePos door, uint8_t area) {
        place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, NORTH);
        for(unsigned i = 0; i <= 2 * TILE && d.state().area != area; ++i)
            d.frame(BTN_UP);
        require(d.state().area == area, "a cabinet did not let the traveler in");
        d.advance(0, 4800000);
    };
    // Play goes on from the scene's last picture.
    auto left_at = [&](TilePos at, DIRECTION facing) {
        Actor const player = d.state().player;
        require(player.x == at.x * TILE && player.y == at.y * TILE && player.facing == facing,
                "a scene did not leave the traveler where it ended");
    };
    auto play = [&](char const* name) {
        d.measure_frames();
        require(play_scene(d, ended, name, out / "scenes" / name) >= 1, name);
        report_frames(name, d);
    };

    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED, FLAG_ROSE_STARTED})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);

    // The weaver's door is broken in, and the scene plays inside.
    constexpr TilePos door = positions::WeaverDoor;
    place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    d.measure_frames();
    play_scene(
        d, [&] { return d.state().get_flag(FLAG_ROSE_HOUSE) && ended(); },
        "the weaver's house did not play its scene", out / "scenes" / "rose_house");
    report_frames("rose_house", d);
    require(d.state().area == AREA_STONEHAVEN_INTERIORS, "the door did not lead inside");
    constexpr TilePos loom = positions::WeaverLoom, stool = positions::LoomStool;
    left_at({loom.area, (uint8_t)(loom.x + 1), (uint8_t)(loom.y + 1)}, EAST);
    d.advance(0, 4800000);
    d.capture(out / "weavers-house.pgm");

    // The field: the scene, met from the town's side, and the wolves.
    constexpr TileRegion field = positions::RoseFieldRegion;
    leave_house(d, positions::WeaverExit);
    place_player(d, field.tile_at(6, 1), WEST);
    play_scene(
        d, [&] { return !handoffs.pending(); }, "the field's scene did not end",
        out / "scenes" / "rose_field");
    handoffs.fight_follows("the field's scene did not lead into its fight with a single fade in");
    handoffs.win_fight();
    d.tap(BTN_A);
    for(unsigned i = 0; i < 600 && d.battle_address(); ++i)
        d.advance(0, 320000);
    d.advance(0, 8000000);
    require(d.state().get_flag(FLAG_ROSE_FIELD_CLEAR), "the wolves are not beaten");
    left_at({stool.area, (uint8_t)(stool.x + 1), (uint8_t)(stool.y + 1)}, WEST);

    // The islets, with the water moving and the whole party along.
    add_companions(d);
    constexpr TileRegion river = positions::RiverBoardRegion;
    place_player(d, river.tile_at(1, 4), WEST);
    d.advance(0, 48000000);
    d.capture(out / "islets.pgm");
    summary("rose_islets_south", d, 32, BTN_DOWN);
    summary("rose_islets_north", d, 48, BTN_UP);
    summary("rose_islets_east", d, 32, BTN_RIGHT);

    // The cellar: a hat, and the poster's scene.
    walk_in(positions::OldFoldEntrance, AREA_OLD_FOLD);
    d.capture(out / "fold-lobby.pgm");
    // The lesson: a scarecrow in the only way in, to be pushed.
    constexpr TileRegion fold = positions::FoldBoardRegion;
    place_player(d, fold.tile_at(2, 12), NORTH);
    d.advance(0, 3200000);
    d.capture(out / "fold-lesson.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    d.advance(0, 8000000);
    report_frames("rose_fold_push", d);
    d.capture(out / "fold-pushed.pgm");
    summary("rose_fold_lesson_north", d, 32, BTN_UP);
    place_player(d, fold.tile_at(1, 4), WEST);
    d.advance(0, 3200000);
    d.capture(out / "fold-before.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    d.advance(0, 3200000);
    report_frames("rose_fold_trade", d);
    d.capture(out / "fold-traded.pgm");
    require(d.state().player.x / TILE != fold.origin.x + 1 ||
                d.state().player.y / TILE != fold.origin.y + 4,
            "the hat did not trade the traveler");
    summary("rose_fold_north", d, 32, BTN_UP);
    constexpr TilePos poster = positions::FoldPoster;
    place_player(d, {poster.area, poster.x, (uint8_t)(poster.y + 1)}, NORTH);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    read_dialog(d);
    play("rose_act");
    require(d.captions == 1, "the old act did not say when it was");
    require(d.state().get_flag(FLAG_ROSE_FOLD), "the old act was not seen");

    // The hall, whose second board has three scarecrows, two gates, and the most in view.
    tell({FLAG_ROSE_RIVER, FLAG_ROSE_BRIDGE_CLEAR});
    leave_house(d, positions::OldFoldExit);
    d.advance(0, 4800000);
    walk_in(positions::HallOfCabinetsEntrance, AREA_HALL_OF_CABINETS);
    constexpr TileRegion one = positions::HallBoardOneRegion;
    place_player(d, one.tile_at(1, 4), NORTH);
    d.advance(0, 48000000);
    d.capture(out / "hall-one.pgm");
    summary("rose_hall_one_north", d, 32, BTN_UP);
    tell({FLAG_ROSE_HALL_ONE, FLAG_ROSE_HALL_CLEAR});
    constexpr TileRegion two = positions::HallBoardTwoRegion;
    place_player(d, two.tile_at(5, 2), SOUTH);
    d.advance(0, 48000000);
    d.capture(out / "hall-two.pgm");
    summary("rose_hall_two_south", d, 32, BTN_DOWN);
    summary("rose_hall_two_north", d, 32, BTN_UP);

    // Agnes is found, and Pettifer takes her away again.
    tell({FLAG_ROSE_HALL_TWO});
    place_player(d, positions::HallAgnesRoomRegion.tile_at(1, 3), EAST);
    play("rose_agnes");
    require(d.state().get_flag(FLAG_ROSE_AGNES), "Agnes was not found");
    constexpr TilePos way_out = positions::HallWayOut;
    left_at({way_out.area, way_out.x, (uint8_t)(way_out.y + 1)}, NORTH);
    d.advance(0, 4800000);
    d.capture(out / "agnes-gone.pgm");
}

// The last act: the green before the town, the fight, and the end of the quest.
static void verify_finale_scenes(Device& d, fs::path const& out) {
    SceneHandoffs handoffs(d, out);
    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED, FLAG_ROSE_STARTED, FLAG_ROSE_HOUSE,
                     FLAG_ROSE_FIELD_CLEAR, FLAG_ROSE_FOLD, FLAG_ROSE_RIVER, FLAG_ROSE_BRIDGE_CLEAR,
                     FLAG_ROSE_HALL_ONE, FLAG_ROSE_HALL_CLEAR, FLAG_ROSE_HALL_TWO, FLAG_ROSE_AGNES})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);
    d.measure_frames();
    place_player(d, positions::FairGreenRegion.tile_at(3, 1), NORTH);
    play_scene(
        d, [&] { return !handoffs.pending(); }, "the green's scene did not end",
        out / "scenes" / "rose_finale");
    report_frames("rose_finale", d);
    handoffs.fight_follows("the green's scene did not lead into its fight with a single fade in");
    d.capture(out / "showman-fight.pgm");
    handoffs.win_fight();
    handoffs.scene_follows("rose_after", "the victory did not lead into the end with one fade in",
                           "the quest's last scene did not end");
    require(d.state().get_flag(FLAG_ROSE_REPORTED), "the quest is not complete");
    d.capture(out / "rose-rewards.pgm");
}

// The Unbeatable Sir Bertram on the device: his story at the inn, his boards with the whole party
// along, and one of his three falls. The native tests hold the quest's rules and play every board;
// this shows the frames and the pictures.
static void verify_unbeatable_scenes(Device& d, fs::path const& out) {
    SceneHandoffs handoffs(d, out);
    auto ended = [&] { return !handoffs.pending() && d.prompt() == DIALOG_CLOSED; };
    auto tell = [&](std::initializer_list<FLAG> flags) {
        Game g = d.state();
        for(FLAG flag : flags)
            g.flags.set_flag(flag);
        d.set_state(g);
    };
    auto walk_in = [&](TilePos door, uint8_t area) {
        place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, NORTH);
        for(unsigned i = 0; i <= 2 * TILE && d.state().area != area; ++i)
            d.frame(BTN_UP);
        require(d.state().area == area, "a cave did not let the traveler in");
        d.advance(0, 4800000);
    };
    auto play = [&](char const* name) {
        d.measure_frames();
        require(play_scene(d, ended, name, out / "scenes" / name) >= 1, name);
        report_frames(name, d);
    };

    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(uint16_t flag = FLAG_ROSE_STARTED; flag <= FLAG_BERTRAM_STARTED; ++flag)
        story.flags.set_flag((FLAG)flag);
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);

    // His story, asked for at his table.
    enter_house(d, positions::StonehavenInnDoor, AREA_STONEHAVEN_INTERIORS);
    constexpr TilePos table = positions::BertramTable;
    place_player(d, {table.area, table.x, (uint8_t)(table.y - 1)}, SOUTH);
    d.advance(0, 4800000);
    d.capture(out / "bertram-inn.pgm");
    d.tap(BTN_A);
    play("bertram_tale");
    require(d.state().get_flag(FLAG_BERTRAM_HIRED), "Sir Bertram did not set out");
    d.advance(0, 4800000);
    d.capture(out / "bertram-gone.pgm");
    leave_house(d, positions::StonehavenInnExit);
    add_companions(d);

    // The tarn: the lesson's steam, and a march through it.
    walk_in(positions::TarnCaveEntrance, AREA_TARN_CAVE);
    d.capture(out / "tarn-entry.pgm");
    constexpr TileRegion tarn = positions::TarnBoardRegion;
    place_player(d, tarn.tile_at(2, 8), NORTH);
    d.advance(0, 3200000);
    d.capture(out / "tarn-lesson.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    read_dialog(d);
    d.advance(0, 4000000);
    d.capture(out / "tarn-march.pgm");
    d.advance(0, 32000000);
    require(d.prompt() != DIALOG_CLOSED, "Sir Bertram has nothing to say about the steam");
    read_dialog(d);
    d.advance(0, 1600000);
    report_frames("bertram_tarn_march", d);
    d.capture(out / "tarn-marched.pgm");
    summary("bertram_tarn_north", d, 32, BTN_UP);

    // The fight's end plays how it really went.
    tell({FLAG_BERTRAM_TARN_OPEN, FLAG_BERTRAM_TARN_CLEAR, FLAG_CUTSCENE_PENDING});
    play("bertram_tarn_fall");
    d.advance(0, 4800000);
    leave_cave(d, positions::TarnCaveExit);

    // The other two caves, whose boards have the most in view.
    walk_in(positions::TorCaveEntrance, AREA_TOR_CAVE);
    constexpr TileRegion tor = positions::TorBoardRegion;
    place_player(d, tor.tile_at(4, 4), NORTH);
    d.advance(0, 4800000);
    d.capture(out / "tor-board.pgm");
    summary("bertram_tor_north", d, 32, BTN_UP);
    // The plate beside the gate, with the traveler on it and off it.
    place_player(d, tor.tile_at(3, 2), WEST);
    d.advance(0, 4800000);
    d.capture(out / "tor-gate-shut.pgm");
    place_player(d, tor.tile_at(2, 2), EAST);
    d.advance(0, 4800000);
    d.capture(out / "tor-gate-open.pgm");
    // Against the wind, which stops at him on each cell that he comes to.
    place_player(d, tor.tile_at(9, 5), WEST);
    d.advance(0, 4800000);
    d.measure_frames();
    d.tap(BTN_A);
    for(unsigned i = 0; i < 12; ++i) {
        d.advance(0, 1920000);
        d.capture(out / ("tor-march-" + std::to_string(i) + ".pgm"));
    }
    report_frames("bertram_tor_march", d);
    tell({FLAG_BERTRAM_TOR_OPEN, FLAG_BERTRAM_TOR_CLEAR, FLAG_CUTSCENE_PENDING});
    play("bertram_tor_fall");
    d.advance(0, 4800000);
    leave_house(d, positions::TorCaveExit);
    walk_in(positions::CragCaveEntrance, AREA_CRAG_CAVE);
    place_player(d, positions::CragBoardRegion.tile_at(4, 3), NORTH);
    d.advance(0, 4800000);
    d.capture(out / "crag-board.pgm");
    summary("bertram_crag_east", d, 32, BTN_RIGHT);
    tell({FLAG_BERTRAM_CRAG_OPEN, FLAG_BERTRAM_CRAG_CLEAR, FLAG_CUTSCENE_PENDING});
    play("bertram_crag_fall");
    require(d.captions == 3, "one of the three falls did not say when it was");
    d.advance(0, 4800000);
    d.capture(out / "crag-after.pgm");
}

// The strand: Linnet on the shore, the board with both of them on it, the Beast, and the true
// version.
static void verify_beast_scenes(Device& d, fs::path const& out) {
    SceneHandoffs handoffs(d, out);
    auto ended = [&] { return !handoffs.pending() && d.prompt() == DIALOG_CLOSED; };
    auto play = [&](char const* name) {
        d.measure_frames();
        require(play_scene(d, ended, name, out / "scenes" / name) >= 1, name);
        report_frames(name, d);
    };
    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(uint16_t flag = FLAG_ROSE_STARTED; flag <= FLAG_BERTRAM_THREAD; ++flag)
        story.flags.set_flag((FLAG)flag);
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);

    constexpr TilePos coast = positions::ThreadCoast, cave = positions::StrandCaveEntrance;
    place_player(d, {coast.area, coast.x, (uint8_t)(coast.y + 1)}, NORTH);
    d.advance(0, 4800000);
    d.capture(out / "thread.pgm");
    // The trail as it starts, at the inn's door.
    constexpr TilePos door = positions::StonehavenInnDoor;
    place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, SOUTH);
    d.advance(0, 4800000);
    d.capture(out / "thread-inn.pgm");
    summary("bertram_thread_west", d, 32, BTN_LEFT);
    place_player(d, positions::StrandShoreRegion.tile_at(3, 0), SOUTH);
    play("bertram_lunch");
    require(d.state().get_flag(FLAG_BERTRAM_LINNET), "Linnet did not go in");
    d.capture(out / "shore-after.pgm");

    add_companions(d);
    place_player(d, {cave.area, cave.x, (uint8_t)(cave.y + 1)}, NORTH);
    for(unsigned i = 0; i <= 2 * TILE && d.state().area != AREA_STRAND_CAVE; ++i)
        d.frame(BTN_UP);
    require(d.state().area == AREA_STRAND_CAVE, "the strand's cave did not open");
    constexpr TileRegion board = positions::StrandBoardRegion;
    place_player(d, board.tile_at(7, 7), NORTH);
    d.advance(0, 4800000);
    d.capture(out / "strand-board.pgm");
    d.measure_frames();
    d.tap(BTN_A);
    d.advance(0, 24000000);
    report_frames("bertram_strand_march", d);
    d.capture(out / "strand-marched.pgm");
    summary("bertram_strand_west", d, 32, BTN_LEFT);

    // The den's scene leads into its fight, and the victory into the plaque's.
    Game open = d.state();
    open.flags.set_flag(FLAG_BERTRAM_STRAND_OPEN);
    d.set_state(open);
    d.measure_frames();
    place_player(d, positions::StrandDenRegion.tile_at(3, 3), NORTH);
    play_scene(
        d, [&] { return !handoffs.pending(); }, "the den's scene did not end",
        out / "scenes" / "bertram_verse");
    report_frames("bertram_verse", d);
    handoffs.fight_follows("the den's scene did not lead into its fight with a single fade in");
    d.capture(out / "beast-fight.pgm");
    handoffs.win_fight();
    handoffs.scene_follows("bertram_story",
                           "the victory did not lead into the end with one fade in",
                           "the plaque's scene did not end");
    d.advance(0, 4800000);
    d.capture(out / "den-after.pgm");

    // The true version.
    leave_cave(d, positions::StrandCaveExit);
    enter_house(d, positions::StonehavenInnDoor, AREA_STONEHAVEN_INTERIORS);
    constexpr TilePos table = positions::BertramTable;
    place_player(d, {table.area, table.x, (uint8_t)(table.y - 1)}, SOUTH);
    d.advance(0, 4800000);
    d.tap(BTN_A);
    play("bertram_truth");
    require(d.state().get_flag(FLAG_BERTRAM_REPORTED), "the quest is not complete");
    d.capture(out / "bertram-rewards.pgm");
}

// The Backward Burglar in town and on the road: the night at Voss's, the watch, the handcart and
// its fight, tea, and the rounds. The native tests hold the quest's rules.
static void verify_burglar_scenes(Device& d, fs::path const& out) {
    using namespace positions;
    SceneHandoffs handoffs(d, out);
    auto ended = [&] { return !handoffs.pending() && d.prompt() == DIALOG_CLOSED; };
    auto play = [&](char const* name) {
        d.measure_frames();
        require(play_scene(d, ended, name, out / "scenes" / name) >= 1, name);
        report_frames(name, d);
    };
    // Every step of the story up to this flag.
    auto tell = [&](FLAG last) {
        Game g = d.state();
        for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= last; ++flag)
            g.flags.set_flag((FLAG)flag);
        d.set_state(g);
    };
    auto look = [&](TilePos at, char const* name, DIRECTION facing = NORTH) {
        place_player(d, at, facing);
        d.advance(0, 4800000);
        d.capture(out / (std::string(name) + ".pgm"));
    };
    auto below = [](TilePos at) { return TilePos{at.area, at.x, (uint8_t)(at.y + 1)}; };

    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED, FLAG_VOSS_MET})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);

    look(below(OsbertSquare), "osbert");
    enter_house(d, VeteranDoor, AREA_STONEHAVEN_INTERIORS);
    look(below(VossQuarters), "voss-boot");
    d.tap(BTN_A);
    play("burglar_visit");
    require(d.captions == 1, "the visit did not say when it was");
    require(d.state().get_flag(FLAG_BURGLAR_VISIT), "the visit was not told");
    d.advance(0, 4800000);
    d.capture(out / "voss-key.pgm");
    d.tap(BTN_B); // The start of the quest.
    d.advance(0, 4800000);
    leave_house(d, VeteranExit);

    tell(FLAG_BURGLAR_PLAN);
    look({StakeoutSpot.area, StakeoutSpot.x + 3, StakeoutSpot.y + 1}, "watch-before", WEST);
    summary("burglar_street_west", d, 32, BTN_LEFT);
    place_player(d, StakeoutRegion.tile_at(3, 2), WEST);
    play("burglar_watch");
    d.advance(0, 4800000);
    d.capture(out / "watch-after.pgm");
    look({BessCart.area, BessCart.x + 4, BessCart.y}, "cart-before", WEST);
    d.measure_frames();
    place_player(d, HandcartRoadRegion.tile_at(4, 3), WEST);
    play_scene(
        d, [&] { return !handoffs.pending(); }, "the dinner did not end",
        out / "scenes" / "burglar_dinner");
    report_frames("burglar_dinner", d);
    handoffs.fight_follows("the dinner did not lead into its fight with a single fade in");
    handoffs.win_fight();
    handoffs.scene_follows("burglar_cart", "the victory did not lead to the cart with one fade in",
                           "the cart's scene did not end");
    d.advance(0, 4800000);
    d.capture(out / "cart-after.pgm");

    enter_house(d, WidowDoor, AREA_STONEHAVEN_INTERIORS);
    look(below(BessKitchen), "kitchen");
    leave_house(d, WidowExit);
    tell(FLAG_BURGLAR_LEDGER);
    enter_house(d, GranaryDoor, AREA_STONEHAVEN_INTERIORS);
    look(below(BessGranary), "granary");
    look(below(GranaryTrapdoor), "granary-sack");
    d.tap(BTN_A);
    d.advance(0, 4800000);
    d.capture(out / "granary-trapdoor.pgm");
    leave_house(d, GranaryExit);

    tell(FLAG_BURGLAR_OSBERT_CLEAR);
    look(below(OsbertSquare), "rounds-before");
    d.tap(BTN_A);
    play("burglar_rounds");
    require(d.state().get_flag(FLAG_BURGLAR_REPORTED), "the quest is not complete");
    d.advance(0, 4800000);
    d.capture(out / "rounds-after.pgm");
}

// The four stores with the whole party along: each lock's mover under way, the flood winter, and
// Osbert in the last room.
static void verify_store_scenes(Device& d, fs::path const& out) {
    using namespace positions;
    SceneHandoffs handoffs(d, out);
    auto ended = [&] { return !handoffs.pending() && d.prompt() == DIALOG_CLOSED; };
    auto tell = [&](FLAG last) {
        Game g = d.state();
        for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= last; ++flag)
            g.flags.set_flag((FLAG)flag);
        d.set_state(g);
    };
    auto look = [&](TilePos at, char const* name, DIRECTION facing = NORTH) {
        place_player(d, at, facing);
        d.advance(0, 4800000);
        d.capture(out / (std::string(name) + ".pgm"));
    };
    auto enter = [&](TilePos door, uint8_t area, bool press) {
        place_player(d, {door.area, door.x, (uint8_t)(door.y + 1)}, NORTH);
        d.advance(0, 1600000);
        if(press)
            d.tap(BTN_A);
        for(unsigned i = 0; i <= 2 * TILE && d.state().area != area; ++i)
            d.frame(press ? 0 : BTN_UP);
        require(d.state().area == area, "a store did not let the traveler in");
        d.advance(0, 4800000);
    };
    // What a lock does by itself, in pictures.
    auto watch = [&](char const* name, unsigned shots) {
        d.measure_frames();
        d.tap(BTN_A);
        for(unsigned i = 0; i < shots; ++i) {
            d.advance(0, 4800000);
            d.capture(out / (std::string(name) + "-" + std::to_string(i) + ".pgm"));
        }
        report_frames(name, d);
    };

    Game story = d.state();
    story.area = AREA_OUTDOOR;
    story.dimensions = {OUTDOOR_WIDTH, OUTDOOR_HEIGHT};
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_GIANT_DEFEATED, FLAG_VOSS_MET})
        story.flags.set_flag(flag);
    story.npcs = {};
    d.set_state(story);
    tell(FLAG_BURGLAR_KEY);
    add_companions(d);

    look({MillHatch.area, MillHatch.x, (uint8_t)(MillHatch.y + 1)}, "mill-outside");
    enter(MillHatch, AREA_MILL_CELLAR, true);
    d.capture(out / "mill-entry.pgm");
    look(MillBoardRegion.tile_at(4, 6), "mill-lesson", SOUTH);
    summary("burglar_mill_south", d, 24, BTN_DOWN);
    d.advance(0, 4800000);
    d.capture(out / "mill-lesson-down.pgm");
    look(MillBoardRegion.tile_at(4, 3), "mill-board");
    summary("burglar_mill_east", d, 32, BTN_RIGHT);

    // The way on opens the lock, and the rat at the sack beyond it comes for the traveler. The
    // arrow leads to the writing on the wall all along, and then out.
    Game tracked = d.state();
    tracked.selected_quest = QUEST_BACKWARD_BURGLAR;
    d.set_state(tracked);
    place_player(d, MillBoardRegion.tile_at(5, 1), NORTH);
    d.advance(0, 1600000);
    d.measure_frames();
    for(unsigned i = 0; i < 4 * TILE && !d.state().get_flag(FLAG_BURGLAR_MILL_OPEN); ++i)
        d.frame(BTN_UP);
    require(d.state().get_flag(FLAG_BURGLAR_MILL_OPEN), "the way on did not open the mill's lock");
    report_frames("burglar_mill_opens", d);
    d.capture(out / "mill-open.pgm");
    d.measure_frames();
    for(unsigned i = 0; i < 2 * TILE; ++i)
        d.frame(BTN_UP);
    d.capture(out / "mill-rat.pgm");
    for(unsigned i = 0; i < TILE; ++i)
        d.frame(BTN_RIGHT);
    report_frames("burglar_mill_chased", d);
    d.capture(out / "mill-chase.pgm");
    for(unsigned i = 0; i < 400 && !d.battle_address(); ++i)
        d.advance(0, 320000);
    require(d.battle_address(), "the rats of the mill did not fight");
    for(unsigned i = 0; i < 600 && d.battle_phase() != BATTLE_QA_FORMATION; ++i)
        d.advance(0, 320000);
    d.accept_formation();
    handoffs.win_fight();
    d.tap(BTN_A);
    d.advance(0, 32000000);
    require(!d.battle_address() && d.state().get_flag(FLAG_BURGLAR_MILL_CLEAR),
            "the fight in the mill did not end");
    d.capture(out / "mill-clear.pgm");
    look({MillTally.area, MillTally.x, (uint8_t)(MillTally.y + 1)}, "mill-tally");
    d.tap(BTN_A);
    read_dialog(d);
    require(d.state().get_flag(FLAG_BURGLAR_TALLY), "the writing on the wall was not read");
    look({MillNest.area, MillNest.x, (uint8_t)(MillNest.y + 1)}, "mill-way-out", SOUTH);
    look(MillBoardRegion.tile_at(4, 7), "mill-way-out-near", SOUTH);
    leave_house(d, MillCellarExit);

    look({LakeStoreDoor.area, LakeStoreDoor.x, (uint8_t)(LakeStoreDoor.y + 1)}, "lake-outside");
    enter(LakeStoreDoor, AREA_LAKE_STORE, true);
    d.capture(out / "lake-entry.pgm");
    place_player(d, LakeBoardRegion.tile_at(1, 6), NORTH);
    watch("burglar_lake_raft", 4);
    summary("burglar_lake_north", d, 32, BTN_UP);
    d.advance(0, 4800000);
    d.capture(out / "lake-plate.pgm");
    leave_house(d, LakeStoreExit);

    tell(FLAG_BURGLAR_KITCHEN);
    look({QuarryStoreDoor.area, QuarryStoreDoor.x, (uint8_t)(QuarryStoreDoor.y + 1)},
         "quarry-outside");
    enter(QuarryStoreDoor, AREA_QUARRY_STORE, true);
    d.capture(out / "quarry-entry.pgm");
    look(QuarryBoardRegion.tile_at(0, 3), "quarry-cart", EAST);
    watch("burglar_quarry_cart", 5);
    tell(FLAG_BURGLAR_QUARRY_CLEAR);
    look({QuarryLedger.area, QuarryLedger.x, (uint8_t)(QuarryLedger.y + 1)}, "quarry-ledger");
    d.tap(BTN_A);
    d.measure_frames();
    require(play_scene(d, ended, "the flood", out / "scenes" / "burglar_flood") >= 1, "the flood");
    require(d.captions == 1, "the flood did not say when it was");
    report_frames("burglar_flood", d);
    d.advance(0, 4800000);
    d.capture(out / "quarry-after.pgm");
    leave_house(d, QuarryStoreExit);

    tell(FLAG_BURGLAR_SACK);
    enter_house(d, GranaryDoor, AREA_STONEHAVEN_INTERIORS);
    enter(GranaryTrapdoor, AREA_GRANARY_VAULT, false);
    d.capture(out / "vault-entry.pgm");
    place_player(d, GranaryBoardRegion.tile_at(2, 3), NORTH);
    d.advance(0, 4800000);
    d.capture(out / "granary-cord.pgm");
    read_dialog(d);
    watch("burglar_granary_bess", 8);
    tell(FLAG_BURGLAR_GRANARY_FIRST);
    look(VaultBoardRegion.tile_at(4, 3), "vault-cord");
    watch("burglar_vault_bess", 8);
    look(VaultBoardRegion.tile_at(6, 6), "vault-board");
    summary("burglar_vault_east", d, 32, BTN_RIGHT);

    tell(FLAG_BURGLAR_GRANARY_OPEN);
    d.measure_frames();
    place_player(d, {VaultStage.area, VaultStage.x + 1, VaultStage.y + 1}, NORTH);
    play_scene(
        d, [&] { return !handoffs.pending(); }, "Osbert did not finish counting",
        out / "scenes" / "burglar_paid");
    report_frames("burglar_paid", d);
    handoffs.fight_follows("the count did not lead into the fight with a single fade in");
    d.capture(out / "osbert-fight.pgm");
    handoffs.win_fight();
    handoffs.scene_follows("burglar_caught", "the victory did not lead to the end with one fade in",
                           "the last room's scene did not end");
    d.advance(0, 4800000);
    d.capture(out / "vault-after.pgm");
}

// Isolde, from the question in her room to the carriers' hall, in the real guest: the offer and the
// announcement, the follower in the street, and her exchange with Dunn. The traveler is level 7, so
// that the first-hire rule has something to do.
static void verify_isolde_scenes(Device& d, fs::path const& out) {
    auto below = [](TilePos at) { return TilePos{at.area, at.x, (uint8_t)(at.y + 1)}; };
    Game story = d.state();
    for(FLAG flag : {FLAG_TROUBLE_REPORTED, FLAG_WATCHMAN_REPORTED, FLAG_MOON_STARTED,
                     FLAG_MOON_CLEAR, FLAG_MOON_REPORTED})
        story.flags.set_flag(flag);
    for(ITEM_ID item :
        {ITEM_PATHFINDERS_KNIFE, ITEM_PADDED_SHAWL, ITEM_PACK_TOTEM, ITEM_TRAVELERS_BOOTS})
        story.flags.set_flag(equipment_flag(item));
    story.party.members[0].level = 7;
    story.party.members[0].hp = party_max_hp(story.party.members[0]);
    story.npcs = {};
    d.set_state(story);

    // She stands in the first guest room, and the question comes after her own words.
    enter_house(d, positions::InnDoor);
    place_player(d, below(positions::InnGuestStanding), NORTH);
    d.advance(0, 1600000);
    require(d.state().can_interact, "Isolde could not be faced in her room");
    d.measure_frames();
    d.tap(BTN_A);
    read_to_question(d);
    d.capture(out / "isolde-offer.pgm");
    d.tap(BTN_A);
    read_dialog(d);
    d.advance(0, 4800000);
    report_frames("isolde_offer", d);
    Game const joined = d.state();
    require(joined.party.count == 2 && joined.party.members[1].id == NPC_ISOLDE &&
                joined.party.members[1].level == 5 && !joined.party.members[1].experience &&
                joined.party.members[1].movement_class == MOVEMENT_CHARGE &&
                joined.party.members[1].attack_class == ATTACK_FLANK &&
                joined.party.members[1].hp == party_max_hp(joined.party.members[1]) &&
                !d.battle_address(),
            "the offer did not bring Isolde at level 5, with her classes and full health");

    // Out in the street she follows.
    leave_house(d, positions::InnExit);
    summary("isolde_street_south", d, 48, BTN_DOWN);
    d.capture(out / "isolde-street.pgm");
    summary("isolde_street_north", d, 48, BTN_UP);

    // Dunn's hall: her exchange comes once, with the greeting. The weaver is home, and Sir
    // Bertram sews, so that he has no news of either.
    Game settled = d.state();
    for(uint16_t flag = FLAG_ROSE_STARTED; flag <= FLAG_BERTRAM_REPORTED; ++flag)
        settled.flags.set_flag((FLAG)flag);
    for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= FLAG_BURGLAR_REPORTED; ++flag)
        settled.flags.set_flag((FLAG)flag);
    d.set_state(settled);
    enter_house(d, positions::CarriersHallDoor, AREA_STONEHAVEN_INTERIORS);
    place_player(d, below(positions::CarriersHallCounter), NORTH);
    d.advance(0, 1600000);
    require(d.state().can_interact, "Dunn could not be faced at his counter");
    d.measure_frames();
    d.tap(BTN_A);
    unsigned const first = read_dialog(d);
    d.advance(0, 1600000);
    d.capture(out / "isolde-hall.pgm");
    d.tap(BTN_A);
    unsigned const second = read_dialog(d);
    report_frames("isolde_hall", d);
    require(first >= 3 && second == 1 && first > second,
            "Isolde did not find the unmarked stop once, with the greeting");
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"Isolde joins, follows and speaks in the "
                 "carriers' hall\"}\n";
}

static void verify_battle(Device& d, fs::path const& out) {
    // Enter and win while all three followers are active. Later cases use a solo party for defeat.
    add_companions(d);
    start_rat_contact(d);
    auto level_up_capture = out / "victory-level-up.pgm";
    play_grove_battle(d, true, &level_up_capture);
    Game resumed = d.state();
    require(!d.battle_address() && resumed.party.count == PARTY_CAPACITY,
            "the battle did not return all three companions to exploration");
    for(uint8_t i = 1; i < PARTY_CAPACITY; ++i)
        resumed.party.members[i] = {};
    resumed.party.count = 1;
    d.set_state(resumed);
    verify_duel(d, out);
    start_rat_contact(d);
    verify_battle_menu(d, out);
    verify_battle_defeat(d, out);
    verify_obstacle_defeat(d, out);
    verify_battle_load_and_new_game(d);
    verify_early_marks(d, out);
    std::cout << "{\"result\":\"PASS\",\"scenario\":\"victory, battle menu, Game Over, "
                 "Load and New Game\"}\n";
}

int main(int argc, char** argv) try {
    require(argc >= 9 && argc <= 14,
            "device_tests package game_address marker_address serial_address "
            "output_directory "
            "boot|smoke|smoke-functional|gate|transitions|runic-cave|battle|battle-classes|proof|"
            "normal|fxc|functional|sounds|sounds-functional|battle-recordings|idle-long|journal-scaling "
            "dialog_address phase_address "
            "[battle_pointer_address [battle_ready_address [panel_address [workspace_address "
            "[frame_busy_address]]]]]");
    check_timing = check_timing && std::string(argv[6]) != "functional" &&
                   std::string(argv[6]) != "smoke-functional" &&
                   std::string(argv[6]) != "sounds-functional";
    if(!check_timing)
        std::cout << "{\"timing_checks_enforced\":false,\"mode\":\"" << argv[6] << "\"}\n";
    fs::path package = argv[1], out = argv[5];
    fs::create_directories(out);
    unsigned g = std::stoul(argv[2]), m = std::stoul(argv[3]), s = std::stoul(argv[4]);
    unsigned q = std::stoul(argv[7]);
    if(argc == 14)
        frame_busy_arg = std::stoul(argv[13]);
    Device d(package, g, m, s, q, std::string(argv[6]) == "proof");
    d.phase_addr = std::stoul(argv[8]);
    if(argc >= 10)
        d.battle_pointer_addr = std::stoul(argv[9]);
    if(argc >= 11)
        d.battle_ready_addr = std::stoul(argv[10]);
    if(argc >= 12)
        d.panel_addr = std::stoul(argv[11]);
    if(argc >= 13)
        workspace_address_arg = std::stoul(argv[12]);
    d.workspace_addr = workspace_address_arg;
    if(d.proof) {
        d.frame();
        summary("m0_proof", d, 30);
        d.capture(out / "proof-visible.pgm");
        return 0;
    }
    if(std::string(argv[6]) == "idle-long") {
        d.open_title();
        start_new_game(d);
        summary("idle_long", d, 550);
        return 0;
    }

    if(std::string(argv[6]) == "boot") {
        verify_boot(d, out);
        Device skipped(package, g, m, s, q);
        verify_opening_skip(skipped, out);
        verify_dialog_answer_guard(skipped);
        return 0;
    }
    if(std::string(argv[6]) == "smoke" || std::string(argv[6]) == "smoke-functional") {
        verify_smoke(d, package, out);
        return 0;
    }
    if(std::string(argv[6]) == "gate" || std::string(argv[6]) == "transitions") {
        d.open_title();
        start_new_game(d);
        if(std::string(argv[6]) == "gate") {
            verify_gate(d, out);
        } else {
            skip_story(d);
            verify_transitions(d);
        }
        return 0;
    }
    if(std::string(argv[6]) == "journal-scaling") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_journal_scaling(d);
        return 0;
    }
    if(std::string(argv[6]) == "runic-cave") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_runic_cave(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "companions") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_companions(d);
        return 0;
    }
    if(std::string(argv[6]) == "explorer") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_explorer_frames(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "village") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_village(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "doorway") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_doorway(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "breach") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_breach(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "scenes") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "chains") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_chains_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "mirror") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_mirror_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "practice") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_practice_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "moon") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_moon_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "lowland") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_lowland_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "graveyard") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_graveyard_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "wilderness") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_wilderness_frames(d);
        return 0;
    }
    if(std::string(argv[6]) == "vanishing") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_vanishing_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "finale") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_finale_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "unbeatable") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_unbeatable_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "beast") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_beast_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "burglar") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_burglar_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "stores") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_store_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "gatehouse") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_gatehouse_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "isolde") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_isolde_scenes(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "battle") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        verify_battle(d, out);
        return 0;
    }
    if(std::string(argv[6]) == "battle-classes" || std::string(argv[6]) == "battle-recordings") {
        d.open_title();
        start_new_game(d);
        skip_story(d);
        if(std::string(argv[6]) == "battle-recordings")
            record_battle_review(d, out);
        else
            verify_battle_classes(d, out);
        return 0;
    }

    d.open_title();
    require(d.serial() == 0, "title unexpectedly advanced exploration");
    require(d.music_enabled(), "the title has no music");
    unsigned title_song = audio_pointer(d, AUDIO_MUSIC_START);
    d.capture(out / "title.pgm");
    {
        // The title never stands still: the flag alone changes it within a second.
        d.ab->advance(0);
        auto before = d.ab->peripherals.display.filtered_pixels;
        d.advance(0, 16000000);
        d.ab->advance(0);
        require(before != d.ab->peripherals.display.filtered_pixels, "title is not animated");
        require(d.serial() == 0, "animated title advanced exploration");
    }
    start_new_game(d);
    require(d.serial() != 0 && d.state().ticks != 0, "new game did not start exploration");
    // The title song fades out and the area's song takes over; the fade lowers the music
    // attenuation while it runs, so the audio checks wait for it.
    require(settled_song(d) != title_song, "starting a game kept the title song");
    skip_story(d);
    if(std::string(argv[6]) == "sounds" || std::string(argv[6]) == "sounds-functional") {
        verify_sounds(d);
        std::cout << "{\"result\":\"PASS\",\"scenario\":\"menu, ambient and boulder sounds\"}\n";
        return 0;
    }
    verify_options(d, out);
    verify_pause_party(d, out);
    Game before_perk = d.state();
    verify_perk_choice(d, out);
    d.set_state(before_perk);
    require(d.ab->core_state.cpu.timer1.ocrNa == 127, "new game did not default to 16 kHz audio");
    d.verify_music();
    require(d.state().player.x == positions::PlayerStart.x * TILE &&
                d.state().player.y == positions::PlayerStart.y * TILE,
            "wrong spawn");
    require(d.state().dimensions.width_tiles == OUTDOOR_WIDTH &&
                d.state().dimensions.height_tiles == OUTDOOR_HEIGHT,
            "wrong map dimensions");
    unsigned actors = 0;
    for(auto const& n : d.state().npcs.actors)
        actors += n.id != NPC_NONE;
    require(actors == 0, "the clearing has company");
    verify_actor_layers(d, out);
    summary("idle_clearing", d, 30);
    d.capture(out / "clearing.pgm");

    auto before_rat = d.state();
    place_rat_contact(d);
    {
        d.measure_frames();
        FadeTrace trace(d);
        press_with_music_fade(d);
        trace.verify("battle_entry");
    }
    d.accept_formation();
    {
        Game current = d.state();
        BattleState deployed = d.battle_state();
        require(deployed.unit_count == current.party.count + 1,
                "encounter did not deploy the saved party plus its enemies");
        for(uint8_t i = 0; i < current.party.count; ++i)
            require(deployed.units[i].id == battle_party_id(i) &&
                        deployed.units[i].hp == current.party.members[i].hp,
                    "battle did not preserve saved party HP and identity");
    }
    d.capture(out / "rat-battle.pgm");
    verify_battle_menu(d, out);
    auto level_up_capture = out / "victory-level-up.pgm";
    play_grove_battle(d, true, &level_up_capture);
    start_rat_contact(d);
    verify_battle_defeat(d, out);
    d.set_state(before_rat);
    d.frame();
    verify_house_fades(d);

    // Eliza's quest completes and earns a level.
    Game before_social = d.state();
    verify_quest_level_up(d, out);
    d.set_state(before_social);
    d.frame();
    set_test_options(d);

    {
        Interaction timing(d);
        d.advance(0, 800000);
        d.tap(BTN_B);
        d.advance(0, 3200000);
        timing.verify("pause_open");
    }
    auto menu_state = d.state();
    unsigned menu_serial = d.serial();
    d.advance(0, 3200000);
    auto after_wait = d.state();
    require(d.serial() == menu_serial && !memcmp(&menu_state, &after_wait, sizeof(Game)),
            "menu did not pause exploration");
    d.verify_music();
    d.capture(out / "menu.pgm");
    require(pause_row_visible(d, 6),
            "overworld menu did not show Map or hid an invalid save incorrectly");

    // Map owns its loop and returns directly to gameplay.
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Audio
    d.tap(BTN_UP); // Jukebox
    d.tap(BTN_UP); // Map
    d.tap(BTN_A);
    d.advance(0, 8000000);
    auto after_map = d.state();
    require(d.serial() == menu_serial && !memcmp(&menu_state, &after_map, sizeof(Game)),
            "world map advanced or changed gameplay");
    d.verify_music();
    d.tap(BTN_B);
    d.advance(0, 8000000);
    require(d.serial() != menu_serial, "Map did not resume exploration");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    // The Journal lists the finished way home, so its detail view has text to draw.
    Game before_quest = d.state();
    menu_state = d.state();
    menu_serial = d.serial();
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP); // Journal
    d.tap(BTN_A);
    d.tap(BTN_LEFT);
    d.tap(BTN_RIGHT);
    d.advance(0, 8000000);
    d.capture(out / "journal.pgm");
    auto after_journal = d.state();
    require(d.serial() == menu_serial && !memcmp(&menu_state, &after_journal, sizeof(Game)),
            "Journal advanced simulation");
    require(d.ab->core_state.cpu.timer1.ocrNa == 127, "Audio changed the audio rate");
    // A opens the quest's detail view, where the summary is wrapped and the goal is drawn.
    d.tap(BTN_A);
    d.advance(0, 8000000);
    d.capture(out / "journal-detail.pgm");
    auto detail = d.state();
    require(d.serial() == menu_serial && !memcmp(&menu_state, &detail, sizeof(Game)),
            "Journal detail advanced simulation");
    d.tap(BTN_B); // The detail view returns to the list.
    d.advance(0, 8000000);
    d.set_state(before_quest); // Later device checks keep the state they had before this menu.
    d.tap(BTN_B); // Back to gameplay, then reopen the pause menu for Party.
    d.advance(0, 8000000);
    require(d.serial() != menu_serial, "Journal did not resume exploration");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    menu_serial = d.serial();
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP);
    d.tap(BTN_UP); // Party
    d.tap(BTN_A);
    d.advance(0, 8000000);
    d.capture(out / "party.pgm");
    require(d.serial() == menu_serial, "Party advanced simulation");
    d.tap(BTN_B);
    d.advance(0, 8000000);
    require(d.serial() != menu_serial, "Party did not resume exploration");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    menu_serial = d.serial();
    d.tap(BTN_DOWN); // Save
    d.tap(BTN_A);
    require(confirmation_visible(d), "Save did not open the acknowledgment panel");
    auto saved = d.state();
    auto sector = d.sector();
    require((sector[0] | (uint16_t)sector[1] << 8) == sizeof(Game) && sector[2] == SAVE_VERSION &&
                !memcmp(sector.data() + 2, &saved, sizeof(Game)),
            "physical save did not contain the live Game object");
    // Closing with B reverses the slide and restores the world. Reopen and resume with A.
    {
        Interaction timing(d);
        d.tap(BTN_B);
        d.frame();
        timing.verify("pause_close");
    }
    require(d.serial() != menu_serial, "B did not resume exploration");
    d.tap(BTN_B);
    d.advance(0, 1600000);
    menu_serial = d.serial();
    d.tap(BTN_UP); // New Game
    require(pause_row_visible(d, 6), "saved outdoor menu did not render its final row");
    d.capture(out / "menu-saved.pgm");
    d.tap(BTN_DOWN); // Wrap to Resume
    d.tap(BTN_A);
    d.frame();
    require(d.serial() != menu_serial, "Resume did not resume exploration");

    // Load restores persistent state and refreshes the cache before exploration resumes.
    Game changed = d.state();
    changed.gold = saved.gold + 123;
    changed.supplies.quantity[SUPPLY_POTION] = 0;
    changed.player = {(uint16_t)(positions::AldenDoor.x * TILE),
                      (uint16_t)((positions::AldenDoor.y + 1) * TILE), NORTH, 0};
    d.set_state(changed);
    d.advance(0, 1600000);
    d.tap(BTN_A);
    d.advance(0, 4800000);
    require(d.state().area == AREA_VILLAGE_INTERIORS, "load fixture did not enter the house");
    open_audio(d, true);
    d.tap(BTN_DOWN);
    d.tap(BTN_LEFT);
    d.tap(BTN_DOWN);
    d.tap(BTN_LEFT);
    verify_audio_options(d, 187, 153);
    d.tap(BTN_B);
    d.frame();
    d.tap(BTN_B);
    d.advance(0, 1600000);
    require(pause_row_visible(d, 6),
            "interior menu did not show Load while hiding Map");
    d.tap(BTN_UP); // New Game
    d.tap(BTN_UP); // Load
    {
        Interaction timing(d);
        d.tap(BTN_A);
        d.frame();
        timing.verify("pause_load");
    }
    auto menu_loaded = d.state();
    require(!memcmp(&menu_loaded.supplies, &saved.supplies, sizeof(Supplies)),
            "physical load did not restore supplies");
    require(menu_loaded.gold == saved.gold && menu_loaded.area == saved.area &&
                menu_loaded.player.x == saved.player.x && menu_loaded.player.y == saved.player.y &&
                menu_loaded.view.cache.origin_tx == saved.view.cache.origin_tx &&
                menu_loaded.view.cache.origin_ty == saved.view.cache.origin_ty,
            "pause Load did not restore the saved world");
    require(menu_loaded.options.music == 11 && menu_loaded.options.sfx == 9,
            "Load overwrote options edited during this session");
    verify_audio_options(d, 187, 153);
    d.capture(out / "menu-loaded.pgm");

    Device restarted(package, g, m, s, q);
    restarted.phase_addr = d.phase_addr;
    restarted.import_sector(sector);
    restarted.open_title();
    require(restarted.state().gold == 0, "startup validation did not restore new-game defaults");
    require(restarted.state().options.music == 12 && restarted.state().options.sfx == 10,
            "startup did not load saved options");
    verify_audio_options(restarted, 204, 170);
    require(restarted.serial() == 0, "restart did not show title");
    require(restarted.music_enabled(), "the continue title has no music");
    unsigned continue_title_song = audio_pointer(restarted, AUDIO_MUSIC_START);
    restarted.tap(BTN_A);
    restarted.frame();
    auto loaded = restarted.state();
    require(restarted.serial() != 0 && loaded.area == saved.area &&
                loaded.player.x == saved.player.x && loaded.player.y == saved.player.y &&
                loaded.gold == saved.gold,
            "fresh emulator save/load mismatch");
    restarted.verify_music();
    require(settled_song(restarted) != continue_title_song,
            "continuing a game kept the title song");
    restarted.capture(out / "restarted.pgm");
    restarted.hold(BTN_DOWN, 20);
    require(restarted.state().player.y > saved.player.y, "16x16 pixel movement failed");
    summary("pixel_scroll", restarted, 30, BTN_DOWN);
    summary("dense_collision", restarted, 30, BTN_LEFT);
    restarted.capture(out / "forest.pgm");

    // B continues a saved game from the title just as A does.
    Device continued(package, g, m, s, q);
    continued.import_sector(sector);
    continued.open_title();
    enter_exploration_with_fade(continued, BTN_B);
    auto resumed = continued.state();
    require(continued.serial() != 0 && resumed.area == saved.area &&
                resumed.player.x == saved.player.x && resumed.player.y == saved.player.y &&
                resumed.gold == saved.gold,
            "B on the title did not continue the saved game");
    require(resumed.options.music == 12 && resumed.options.sfx == 10,
            "Continue reset startup options");
    settled_song(continued);
    verify_audio_options(continued, 204, 170);
    continued.tap(BTN_B);
    continued.advance(0, 1600000);
    Game changed_continue = continued.state();
    changed_continue.gold = saved.gold + 123;
    continued.set_state(changed_continue);
    continued.tap(BTN_UP); // New Game
    continued.tap(BTN_UP); // Load
    continued.tap(BTN_A);
    continued.frame();
    require(continued.serial() != 0 && continued.state().gold == saved.gold,
            "continuing a game lost the save flag checked at startup");

    sector[2] ^= 0x40; // Invalid Game layout version; there is no checksum.
    Device corrupt(package, g, m, s, q);
    corrupt.import_sector(sector);
    corrupt.open_title();
    verify_audio_options(corrupt, 255, 255);
    // Startup validation must already have hidden the invalid Load entry.
    start_new_game(corrupt);
    corrupt.tap(BTN_B);
    corrupt.advance(0, 1600000);
    corrupt.tap(BTN_UP); // New Game
    corrupt.tap(BTN_UP); // With Load hidden, Audio comes before New Game.
    unsigned corrupt_serial = corrupt.serial();
    corrupt.tap(BTN_A);
    corrupt.advance(0, 3200000);
    require(corrupt.serial() == corrupt_serial, "startup accepted an invalid save payload");
    corrupt.tap(BTN_B);
    corrupt.frame();

    // With no valid save, B starts a new game as A does.
    Device invalid_continue(package, g, m, s, q);
    invalid_continue.import_sector(sector);
    invalid_continue.open_title();
    invalid_continue.tap(BTN_B);
    watch_opening(invalid_continue);
    read_dialog(invalid_continue);
    invalid_continue.frame();
    require(invalid_continue.serial() != 0 && invalid_continue.state().gold == 0,
            "B on the title did not start a new game over a corrupt save");
    require(invalid_continue.music_enabled(), "new game after a corrupt save has no music");
    std::cout
        << "{\"result\":\"PASS\",\"scenario\":\"16x16 world, encounters, menus, save/restart and "
           "scrolling with the animated pause menu\"}\n";
    return 0;
} catch(std::exception const& error) {

    std::cerr << "FAIL " << error.what() << '\n';
    return 1;
}
#endif
