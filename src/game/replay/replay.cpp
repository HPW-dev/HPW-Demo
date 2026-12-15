#include "pch.hpp"
#include "replay.hpp"
#include "replay-io.hpp"


namespace replay {

static state g_state {state::idle};


state current_state() { return g_state; }

} // replay ns
