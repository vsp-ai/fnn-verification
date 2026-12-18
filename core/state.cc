
#include "core/state.h"

State::State(StateRegistry::PackedStateBin bin_, StateRegistry* registry, StateID_type id):
    StateBase(registry->get_state_size())
    , bin(bin_)
    , stateRegistry(registry)
    , intPacker(&registry->get_int_packer())
    , id(id) {
}

State::~State() {

    if (not stateRegistry) { // free buffer for unregistered states

        PLAJA_ASSERT(id == STATE::none)

        bin.free();

    }

}

PLAJA::integer State::get_int(VariableIndex_type var) const {
    PLAJA_ASSERT(var < get_int_state_size())
    return intPacker->get(bin.g_int(), var);
}

PLAJA::floating State::get_float(VariableIndex_type var) const {
    PLAJA_ASSERT(get_int_state_size() <= var)
    PLAJA_ASSERT(var < get_int_state_size() + get_floating_state_size())
    auto var_offset = var - get_int_state_size();
    PLAJA_ASSERT(var_offset < get_floating_state_size())
    return bin.g_float()[var_offset];
}

//

void State::set_int(VariableIndex_type var, PLAJA::integer val) {
    PLAJA_ASSERT(id == STATE::none)
    PLAJA_ASSERT(var < get_int_state_size())
    PLAJA_ASSERT(is_valid(var, val))
    intPacker->set(bin.g_int(), var, val);
}

void State::set_float(VariableIndex_type var, PLAJA::floating val) {
    PLAJA_ASSERT(id == STATE::none)
    PLAJA_ASSERT(get_int_state_size() <= var)
    PLAJA_ASSERT(var < get_int_state_size() + get_floating_state_size())
    PLAJA_ASSERT(is_valid(var, val))
    auto var_offset = var - get_int_state_size();
    PLAJA_ASSERT(var_offset < get_floating_state_size())
    bin.g_float()[var_offset] = val;
}
