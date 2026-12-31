/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery.cpp Test the rules of the recovery mode. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"

#include "../recovery.h"

#include "../safeguards.h"

/**
 * Get a medium recovery that has met every goal, so each test can break a single one.
 * @return The progress of the recovery.
 */
static RecoveryProgress MakeHealthyProgress()
{
	return {.mode = RecoveryMode::Medium, .initial_debt = 300000, .months_left = 12, .profitable_quarters = 4};
}

TEST_CASE("Recovery - rules get harder with the difficulty")
{
	const RecoveryRules &easy = GetRecoveryRules(RecoveryMode::Easy);
	const RecoveryRules &medium = GetRecoveryRules(RecoveryMode::Medium);
	const RecoveryRules &hard = GetRecoveryRules(RecoveryMode::Hard);

	CHECK(easy.debt < medium.debt);
	CHECK(medium.debt < hard.debt);
	CHECK(easy.cash > medium.cash);
	CHECK(medium.cash > hard.cash);
	CHECK(easy.years > medium.years);
	CHECK(medium.years > hard.years);
	CHECK(easy.target_debt_percent > medium.target_debt_percent);
	CHECK(medium.target_debt_percent > hard.target_debt_percent);
}

TEST_CASE("Recovery - rules are consistent")
{
	for (RecoveryMode mode : {RecoveryMode::Easy, RecoveryMode::Medium, RecoveryMode::Hard}) {
		const RecoveryRules &rules = GetRecoveryRules(mode);

		/* The loan can only be changed in fixed steps. */
		CHECK(rules.debt % LOAN_INTERVAL == 0);
		/* The initial cash alone must not be enough to reach the target debt. */
		CHECK(rules.debt - rules.cash > rules.debt * rules.target_debt_percent / 100);
		/* The needed quarters must fit in the available time. */
		CHECK(rules.profitable_quarters < rules.years * 4);
		CHECK(rules.stopped_vehicles < rules.vehicles);
	}
}

TEST_CASE("Recovery - target debt is based on the initial debt")
{
	CHECK(GetRecoveryTargetDebt({.mode = RecoveryMode::Easy, .initial_debt = 200000}) == 100000);
	CHECK(GetRecoveryTargetDebt({.mode = RecoveryMode::Medium, .initial_debt = 300000}) == 120000);
	CHECK(GetRecoveryTargetDebt({.mode = RecoveryMode::Hard, .initial_debt = 400000}) == 100000);
	/* With inflation. */
	CHECK(GetRecoveryTargetDebt({.mode = RecoveryMode::Medium, .initial_debt = 3000000}) == 1200000);
}

TEST_CASE("Recovery - profitable quarters must be consecutive")
{
	/* Expenses are stored as negative values. */
	CHECK(CountProfitableQuarters(0, 1000, -999) == 1);
	CHECK(CountProfitableQuarters(3, 1000, -999) == 4);
	CHECK(CountProfitableQuarters(3, 1000, -1001) == 0);
	CHECK(CountProfitableQuarters(3, 1000, -1000) == 0);
	CHECK(CountProfitableQuarters(UINT8_MAX, 1000, 0) == UINT8_MAX);
}

TEST_CASE("Recovery - a company without transport income makes no profit")
{
	/* Selling vehicles is neither income nor expenses, so nothing is left after selling the fleet. */
	CHECK(CountProfitableQuarters(3, 0, 0) == 0);
	CHECK(CountProfitableQuarters(3, 0, -500) == 0);
}

TEST_CASE("Recovery - inactive in a normal game")
{
	CHECK(GetRecoveryStatus({}, 0, 0) == RecoveryStatus::Inactive);
	CHECK(GetRecoveryStatus({}, -1000000, 300000) == RecoveryStatus::Inactive);
}

TEST_CASE("Recovery - won when every goal is met")
{
	CHECK(GetRecoveryStatus(MakeHealthyProgress(), 0, 120000) == RecoveryStatus::Won);
	CHECK(GetRecoveryStatus(MakeHealthyProgress(), 50000, 0) == RecoveryStatus::Won);
}

TEST_CASE("Recovery - every goal is needed")
{
	/* Too much debt. */
	CHECK(GetRecoveryStatus(MakeHealthyProgress(), 0, 120001) == RecoveryStatus::InProgress);
	/* Negative balance, which is a debt as well. */
	CHECK(GetRecoveryStatus(MakeHealthyProgress(), -1, 0) == RecoveryStatus::InProgress);
	/* Not enough profitable quarters, for example after selling the fleet to repay the loan. */
	RecoveryProgress progress = MakeHealthyProgress();
	progress.profitable_quarters = 3;
	CHECK(GetRecoveryStatus(progress, 1000000, 0) == RecoveryStatus::InProgress);
}

TEST_CASE("Recovery - deadline")
{
	RecoveryProgress progress = MakeHealthyProgress();

	progress.months_left = 1;
	CHECK(GetRecoveryStatus(progress, 0, 300000) == RecoveryStatus::InProgress);

	progress.months_left = 0;
	CHECK(GetRecoveryStatus(progress, 0, 300000) == RecoveryStatus::Lost);
	/* Meeting the goals in the very last month still counts. */
	CHECK(GetRecoveryStatus(progress, 0, 120000) == RecoveryStatus::Won);
}

TEST_CASE("Recovery - start values follow the inflation")
{
	static constexpr uint64_t NO_INFLATION = 1 << 16;

	CHECK(GetRecoveryStartLoan(RecoveryMode::Medium, NO_INFLATION) == 300000);
	CHECK(GetRecoveryStartMoney(RecoveryMode::Medium, NO_INFLATION) == 40000);
	CHECK(GetRecoveryStartLoan(RecoveryMode::Medium, NO_INFLATION * 2) == 600000);
	CHECK(GetRecoveryStartMoney(RecoveryMode::Medium, NO_INFLATION * 2) == 80000);

	/* 300000 * 1.05 is 315000, but the loan can only be changed in fixed steps. */
	CHECK(GetRecoveryStartLoan(RecoveryMode::Medium, NO_INFLATION * 105 / 100 + 1) == 310000);

	/* The maximum inflation must not overflow. */
	CHECK(GetRecoveryStartLoan(RecoveryMode::Hard, MAX_INFLATION) > GetRecoveryStartLoan(RecoveryMode::Easy, MAX_INFLATION));
	CHECK(GetRecoveryStartLoan(RecoveryMode::Hard, MAX_INFLATION) % LOAN_INTERVAL == 0);
}

TEST_CASE("Recovery - months pass until the deadline")
{
	RecoveryProgress progress = MakeHealthyProgress();
	progress.months_left = 2;

	CHECK(AdvanceRecoveryMonth(progress, 0, 300000) == RecoveryStatus::InProgress);
	CHECK(progress.months_left == 1);
	CHECK_FALSE(IsRecoveryLost(progress));

	CHECK(AdvanceRecoveryMonth(progress, 0, 300000) == RecoveryStatus::Lost);
	CHECK(progress.months_left == 0);
	CHECK(IsRecoveryLost(progress));
}

TEST_CASE("Recovery - a lost recovery can not be won afterwards")
{
	RecoveryProgress progress = MakeHealthyProgress();
	progress.months_left = 0;

	CHECK(AdvanceRecoveryMonth(progress, 1000000, 0) == RecoveryStatus::Lost);
	CHECK(progress.months_left == 0);
}

TEST_CASE("Recovery - winning in the last month")
{
	RecoveryProgress progress = MakeHealthyProgress();
	progress.months_left = 1;

	CHECK(AdvanceRecoveryMonth(progress, 0, 120000) == RecoveryStatus::Won);
}

TEST_CASE("Recovery - nothing happens in a normal game")
{
	RecoveryProgress progress;

	CHECK(AdvanceRecoveryMonth(progress, -1000000, 300000) == RecoveryStatus::Inactive);
	CHECK(progress.months_left == 0);
	CHECK_FALSE(IsRecoveryLost(progress));
}
