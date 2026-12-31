/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery.h Rules of the recovery mode, in which a player starts with a company in crisis. */

#ifndef RECOVERY_H
#define RECOVERY_H

#include "economy_type.h"

/** Difficulty of the recovery mode. */
enum class RecoveryMode : uint8_t {
	Off, ///< Normal game, the recovery mode is not used.
	Easy, ///< Small debt and plenty of time.
	Medium, ///< The intended challenge.
	Hard, ///< Large debt and little time.
	End, ///< End marker.
};

/** Outcome of the recovery so far. */
enum class RecoveryStatus : uint8_t {
	Inactive, ///< There is nothing to recover.
	InProgress, ///< The goals are not met, but there is time left.
	Won, ///< The company is healthy again.
	Lost, ///< The time ran out before the goals were met.
};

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

/** Progress of the recovery of a company. */
struct RecoveryProgress {
	RecoveryMode mode = RecoveryMode::Off; ///< Difficulty of this recovery.
	Money initial_debt = 0; ///< Loan at the start of the game, including inflation.
	uint16_t months_left = 0; ///< Economy months until the deadline.
	uint8_t profitable_quarters = 0; ///< Number of consecutive quarters with a profit until now.
};

const RecoveryRules &GetRecoveryRules(RecoveryMode mode);
Money GetRecoveryTargetDebt(const RecoveryProgress &progress);
uint8_t CountProfitableQuarters(uint8_t previous, Money income, Money expenses);
RecoveryStatus GetRecoveryStatus(const RecoveryProgress &progress, Money money, Money loan);

#endif /* RECOVERY_H */
