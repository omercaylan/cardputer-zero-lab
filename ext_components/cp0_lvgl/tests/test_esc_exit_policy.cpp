/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "cp0_esc_exit_policy.hpp"

#include <cassert>

int main()
{
    cp0_esc_exit_policy::StateMachine policy;
    auto decision = policy.update(1000, true);
    assert(!decision.show_hint && !decision.send_terminate);
    decision = policy.update(1499, true);
    assert(!decision.show_hint && !decision.send_terminate);
    decision = policy.update(1500, true);
    assert(decision.show_hint && !decision.send_terminate);
    decision = policy.update(2199, true);
    assert(!decision.send_terminate);
    decision = policy.update(2200, true);
    assert(decision.send_terminate && !decision.send_kill);
    decision = policy.update(5199, true);
    assert(!decision.send_kill);
    decision = policy.update(5200, true);
    assert(decision.send_kill);

    cp0_esc_exit_policy::StateMachine released;
    released.update(0, true);
    decision = released.update(500, true);
    assert(decision.show_hint);
    decision = released.update(501, false);
    assert(decision.hide_hint);
    released.update(1000, true);
    decision = released.update(2199, true);
    assert(!decision.send_terminate);

    cp0_esc_exit_policy::StateMachine graceful;
    graceful.update(0, true);
    graceful.update(1200, true);
    decision = graceful.update(4100, true);
    assert(!decision.send_kill);
    decision = graceful.finish();
    assert(decision.hide_hint);
}
