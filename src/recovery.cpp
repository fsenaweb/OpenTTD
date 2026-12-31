/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery.cpp Implementation of the rules of the recovery mode. */

#include "stdafx.h"

#include "recovery.h"

#include "safeguards.h"

/** Balance of the recovery mode; this is the only place with these values. */
static const EnumIndexArray<RecoveryRules, RecoveryMode, RecoveryMode::End> _recovery_rules = {{{
	/*  debt,   cash, years, target %, quarters, vehicles, stopped */
	{      0,      0,     0,        0,        0,        0,       0 }, // Off
	{ 200000,  60000,     6,       50,        3,       12,       4 }, // Easy
	{ 300000,  40000,     5,       40,        4,       12,       6 }, // Medium
	{ 400000,  25000,     4,       25,        4,       12,       8 }, // Hard
}}};

/**
 * Get the balance values of a difficulty.
 * @param mode The difficulty.
 * @return The balance values.
 */
const RecoveryRules &GetRecoveryRules(RecoveryMode mode)
{
	return _recovery_rules[mode];
}

/**
 * Get the highest loan a company may have to be considered recovered.
 * @param progress The progress of the recovery.
 * @return The highest allowed loan.
 */
Money GetRecoveryTargetDebt(const RecoveryProgress &progress)
{
	return progress.initial_debt * GetRecoveryRules(progress.mode).target_debt_percent / 100;
}

/**
 * Update the number of consecutive profitable quarters at the end of a quarter.
 * @param previous The number of consecutive profitable quarters before this quarter.
 * @param income The income of the quarter.
 * @param expenses The expenses of the quarter, as a negative value like in #CompanyEconomyEntry.
 * @return The new number of consecutive profitable quarters.
 */
uint8_t CountProfitableQuarters(uint8_t previous, Money income, Money expenses)
{
	if (income + expenses <= 0) return 0;
	return previous == UINT8_MAX ? previous : previous + 1;
}

/**
 * Determine the outcome of a recovery.
 * @param progress The progress of the recovery.
 * @param money The current balance of the company.
 * @param loan The current loan of the company.
 * @return The outcome.
 */
RecoveryStatus GetRecoveryStatus(const RecoveryProgress &progress, Money money, Money loan)
{
	if (progress.mode == RecoveryMode::Off) return RecoveryStatus::Inactive;

	/* Check the goals before the deadline, so meeting them in the last month is still a success. */
	if (money >= 0 && loan <= GetRecoveryTargetDebt(progress) &&
			progress.profitable_quarters >= GetRecoveryRules(progress.mode).profitable_quarters) {
		return RecoveryStatus::Won;
	}

	return progress.months_left == 0 ? RecoveryStatus::Lost : RecoveryStatus::InProgress;
}
