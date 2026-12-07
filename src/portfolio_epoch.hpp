#pragma once
#include <cstdint>
namespace p24 {
// An epoch restart changes search order only. Never drops the incumbent
// or a certified global lower bound; caller performs a fresh root search.
inline constexpr bool portfolio_epoch_due(int64_t epoch_ms,int64_t stagnant_ms,int64_t remaining_ms,int64_t interval_ms,bool found,bool deadline){
    return epoch_ms>0 && found && deadline && stagnant_ms>=epoch_ms && remaining_ms>=interval_ms && remaining_ms>=epoch_ms/2;
}
}
