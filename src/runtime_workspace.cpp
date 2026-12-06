#include "runtime_workspace.h"

#include <new>

// Ordinary RAM shared by the world, battle, and cutscene. Host tests can link this without game.cpp.
RuntimeWorkspace runtime_workspace{};

void resume_exploration_workspace() {
    ::new (&runtime_workspace.explore) ExplorationWorkspace;
    runtime_workspace.explore.companions.reset();
}
