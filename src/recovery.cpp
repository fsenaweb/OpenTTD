/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery.cpp Implementation of the rules of the recovery mode. */

#include "stdafx.h"

#include "command_func.h"
#include "company_base.h"
#include "company_func.h"
#include "company_gui.h"
#include "economy_func.h"
#include "misc_cmd.h"
#include "network/network.h"
#include "news_func.h"
#include "openttd.h"
#include "recovery.h"
#include "recovery_gui.h"
#include "strings_func.h"
#include "timer/timer_game_economy.h"

#include "table/strings.h"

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
 * Get the loan of a company at the start of a recovery.
 * @param mode The difficulty.
 * @param inflation The inflation of the prices, with a 16 bit fractional part.
 * @return The loan, rounded down to the steps in which a loan can be changed.
 */
Money GetRecoveryStartLoan(RecoveryMode mode, uint64_t inflation)
{
	int64_t loan = GetRecoveryRules(mode).debt.base() * inflation >> 16;
	return loan / LOAN_INTERVAL * LOAN_INTERVAL;
}

/**
 * Get the money of a company at the start of a recovery.
 * @param mode The difficulty.
 * @param inflation The inflation of the prices, with a 16 bit fractional part.
 * @return The money.
 */
Money GetRecoveryStartMoney(RecoveryMode mode, uint64_t inflation)
{
	return static_cast<int64_t>(GetRecoveryRules(mode).cash.base() * inflation >> 16);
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

/**
 * Check whether a recovery has failed. This is final: the goals can not be met anymore.
 * @param progress The progress of the recovery.
 * @return \c true iff the time ran out.
 */
bool IsRecoveryLost(const RecoveryProgress &progress)
{
	return progress.mode != RecoveryMode::Off && progress.months_left == 0;
}

/**
 * Let a month pass for a recovery.
 * @param progress The progress of the recovery, which gets updated.
 * @param money The current balance of the company.
 * @param loan The current loan of the company.
 * @return The outcome.
 */
RecoveryStatus AdvanceRecoveryMonth(RecoveryProgress &progress, Money money, Money loan)
{
	if (progress.mode == RecoveryMode::Off) return RecoveryStatus::Inactive;
	if (IsRecoveryLost(progress)) return RecoveryStatus::Lost;

	progress.months_left--;
	return GetRecoveryStatus(progress, money, loan);
}

/**
 * Put a new company in crisis. Does nothing when the recovery mode can not be used in this game.
 * @param c The company, which must not have done anything yet.
 * @param mode The difficulty.
 */
void StartRecovery(Company *c, RecoveryMode mode)
{
	if (mode == RecoveryMode::Off) return;
	/* The rules are made for a single player, and are pointless without a limit on the money. */
	if (_networking || _settings_game.difficulty.infinite_money) return;

	c->recovery.mode = mode;
	c->recovery.initial_debt = GetRecoveryStartLoan(mode, _economy.inflation_prices);
	c->recovery.months_left = GetRecoveryRules(mode).years * 12;
	c->recovery.profitable_quarters = 0;

	c->current_loan = c->recovery.initial_debt;
	c->money = GetRecoveryStartMoney(mode, _economy.inflation_prices);
	/* The debt can be higher than the normal limit, which would make the company go bankrupt right away. */
	c->max_loan = c->recovery.initial_debt;

	/* Do not spend the little money there is on replacing the old vehicles, unless the player asks for it. */
	c->settings.engine_renew = false;
}

/**
 * Show a news message about the recovery of a company.
 * @param c The company.
 * @param title The title of the message.
 * @param headline The message itself.
 */
static void AddRecoveryNews(const Company *c, StringID title, EncodedString &&headline)
{
	AddCompanyNewsItem(std::move(headline), std::make_unique<CompanyNewsInformation>(title, c));
}

/**
 * Update the recovery of all companies.
 * Must be called every economy month, after the statistics of the companies are updated.
 */
void UpdateRecoveries()
{
	const bool new_quarter = TimerGameEconomy::month % 3 == 0;

	for (Company *c : Company::Iterate()) {
		RecoveryProgress &progress = c->recovery;
		if (progress.mode == RecoveryMode::Off || IsRecoveryLost(progress)) continue;

		if (new_quarter) {
			const CompanyEconomyEntry &quarter = c->old_economy[0];
			progress.profitable_quarters = CountProfitableQuarters(progress.profitable_quarters, quarter.income, quarter.expenses);
		}

		switch (AdvanceRecoveryMonth(progress, c->money, c->current_loan)) {
			case RecoveryStatus::Won:
				progress = {};
				/* Go back to the normal limit, unless that would put the company in trouble again. */
				c->max_loan = c->current_loan <= _economy.max_loan ? COMPANY_MAX_LOAN_DEFAULT : c->current_loan;
				InvalidateCompanyWindows(c);
				AddRecoveryNews(c, STR_NEWS_RECOVERY_WON_TITLE, GetEncodedString(STR_NEWS_RECOVERY_WON_DESCRIPTION, c->index));
				break;

			case RecoveryStatus::Lost:
				if (c->index != _local_company) break;
				Command<Commands::Pause>::Post(PauseMode::Normal, true);
				ShowRecoveryLostWindow();
				break;

			default:
				if (progress.months_left == 12 || progress.months_left == 3) {
					bool wallclock = TimerGameEconomy::UsingWallclockUnits();
					AddRecoveryNews(c, STR_NEWS_RECOVERY_DEADLINE_TITLE,
							GetEncodedString(wallclock ? STR_NEWS_RECOVERY_DEADLINE_MINUTES : STR_NEWS_RECOVERY_DEADLINE_MONTHS, c->index, progress.months_left));
				}
				break;
		}
	}
}
