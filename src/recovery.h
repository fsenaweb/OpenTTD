/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery.h Rules of the recovery mode. */

#ifndef RECOVERY_H
#define RECOVERY_H

#include "recovery_type.h"

struct Company;

/** Balance values of a single difficulty; amounts are in British Pounds, without inflation. */
struct RecoveryRules {
	Money debt; ///< Loan at the start of the game.
	Money cash; ///< Money at the start of the game.
	uint8_t years; ///< Time to recover the company, in economy years.
	uint8_t target_debt_percent; ///< Highest share of the initial debt that may be left.
	uint8_t profitable_quarters; ///< Number of consecutive quarters with a profit that is needed.
	uint8_t vehicles; ///< Number of vehicles at the start of the game.
	uint8_t stopped_vehicles; ///< How many of the initial vehicles are stopped.
};

const RecoveryRules &GetRecoveryRules(RecoveryMode mode);
Money GetRecoveryTargetDebt(const RecoveryProgress &progress);
uint8_t CountProfitableQuarters(uint8_t previous, Money income, Money expenses);
Money GetRecoveryStartLoan(RecoveryMode mode, uint64_t inflation);
Money GetRecoveryStartMoney(RecoveryMode mode, uint64_t inflation);
RecoveryStatus GetRecoveryStatus(const RecoveryProgress &progress, Money money, Money loan);
bool IsRecoveryLost(const RecoveryProgress &progress);
RecoveryStatus AdvanceRecoveryMonth(RecoveryProgress &progress, Money money, Money loan);

void StartRecovery(Company *c, RecoveryMode mode);
void UpdateRecoveries();

#endif /* RECOVERY_H */
