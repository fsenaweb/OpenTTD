/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery_gui.cpp Windows of the recovery mode. */

#include "stdafx.h"

#include "command_func.h"
#include "company_base.h"
#include "company_func.h"
#include "fios.h"
#include "gfx_func.h"
#include "misc_cmd.h"
#include "openttd.h"
#include "recovery.h"
#include "recovery_gui.h"
#include "strings_func.h"
#include "timer/timer.h"
#include "timer/timer_game_economy.h"
#include "timer/timer_window.h"
#include "window_func.h"
#include "window_gui.h"
#include "zoom_func.h"

#include "widgets/recovery_widget.h"

#include "table/strings.h"

#include "safeguards.h"

/** The windows of the recovery mode, used as window number. */
enum RecoveryWindowNumber : uint8_t {
	RWN_PROGRESS, ///< #RecoveryWindow
	RWN_LOST, ///< #RecoveryLostWindow
};

/**
 * Get the progress of the recovery of the local company.
 * @return The progress, or \c nullptr when there is no recovery.
 */
static const RecoveryProgress *GetLocalRecovery()
{
	const Company *c = Company::GetIfValid(_local_company);
	return c == nullptr || c->recovery.mode == RecoveryMode::Off ? nullptr : &c->recovery;
}

static constexpr std::initializer_list<NWidgetPart> _nested_recovery_widgets = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_CLOSEBOX, Colours::Grey),
		NWidget(WWT_CAPTION, Colours::Grey, WID_R_CAPTION),
		NWidget(WWT_SHADEBOX, Colours::Grey),
		NWidget(WWT_STICKYBOX, Colours::Grey),
	EndContainer(),
	NWidget(WWT_PANEL, Colours::Grey),
		NWidget(WWT_EMPTY, Colours::Invalid, WID_R_PROGRESS), SetPadding(WidgetDimensions::unscaled.framerect), SetFill(1, 1),
	EndContainer(),
};

/** Window with the goals of the recovery mode, and how far the company is. */
struct RecoveryWindow : Window {
	/** A single line of the window. */
	struct Line {
		std::string text; ///< The text of the line.
		TextColour colour; ///< Colour to draw the line in.
	};

	RecoveryWindow(WindowDesc &desc, WindowNumber number) : Window(desc)
	{
		this->InitNested(number);
	}

	/**
	 * Get the lines to show.
	 * @return The lines, empty when there is no recovery.
	 */
	static std::vector<Line> GetLines()
	{
		const RecoveryProgress *progress = GetLocalRecovery();
		if (progress == nullptr) return {};

		const Company *c = Company::Get(_local_company);
		const Money target_debt = GetRecoveryTargetDebt(*progress);
		const Money profit = c->cur_economy.income + c->cur_economy.expenses;
		const uint8_t needed_quarters = GetRecoveryRules(progress->mode).profitable_quarters;
		const bool wallclock = TimerGameEconomy::UsingWallclockUnits();

		auto goal_colour = [](bool reached) { return reached ? TextColour::Green : TextColour::Red; };
		return {
			{GetString(STR_RECOVERY_DEBT, c->current_loan, target_debt), goal_colour(c->current_loan <= target_debt)},
			{GetString(STR_RECOVERY_BALANCE, c->money), goal_colour(c->money >= 0)},
			{GetString(STR_RECOVERY_QUARTERS, progress->profitable_quarters, needed_quarters), goal_colour(progress->profitable_quarters >= needed_quarters)},
			{GetString(STR_RECOVERY_CURRENT_QUARTER, profit), TextColour::Black},
			{GetString(wallclock ? STR_RECOVERY_TIME_LEFT_MINUTES : STR_RECOVERY_TIME_LEFT_MONTHS, progress->months_left), TextColour::Black},
		};
	}

	std::string GetWidgetString(WidgetID widget, StringID stringid) const override
	{
		if (widget != WID_R_CAPTION) return this->Window::GetWidgetString(widget, stringid);

		const RecoveryProgress *progress = GetLocalRecovery();
		RecoveryMode mode = progress == nullptr ? RecoveryMode::Off : progress->mode;
		return GetString(STR_RECOVERY_CAPTION, STR_CONFIG_SETTING_RECOVERY_MODE_OFF + to_underlying(mode));
	}

	void UpdateWidgetSize(WidgetID widget, Dimension &size, [[maybe_unused]] const Dimension &padding, [[maybe_unused]] Dimension &fill, [[maybe_unused]] Dimension &resize) override
	{
		if (widget != WID_R_PROGRESS) return;

		std::vector<Line> lines = GetLines();
		for (const Line &line : lines) size.width = std::max(size.width, GetStringBoundingBox(line.text).width);
		/* Leave some space for larger numbers, so the window does not change its size all the time. */
		size.width += GetStringBoundingBox("0000").width;
		size.height = static_cast<uint>(lines.size()) * (GetCharacterHeight(FontSize::Normal) + WidgetDimensions::scaled.vsep_normal);
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		if (widget != WID_R_PROGRESS) return;

		Rect line_rect = r;
		for (const Line &line : GetLines()) {
			DrawString(line_rect, line.text, line.colour);
			line_rect.top += GetCharacterHeight(FontSize::Normal) + WidgetDimensions::scaled.vsep_normal;
		}
	}

	void OnGameTick() override
	{
		/* The recovery is over, there is nothing left to show. */
		if (GetLocalRecovery() == nullptr) this->Close();
	}

	/** Regularly update the numbers. */
	const IntervalTimer<TimerWindow> refresh_interval = {std::chrono::seconds(1), [this](auto) {
		this->SetDirty();
	}};
};

static WindowDesc _recovery_desc(
	WindowPosition::Automatic, "recovery", 0, 0,
	WindowClass::Recovery, WindowClass::None,
	{},
	_nested_recovery_widgets
);

static constexpr std::initializer_list<NWidgetPart> _nested_recovery_lost_widgets = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_CAPTION, Colours::Red), SetStringTip(STR_RECOVERY_LOST_CAPTION),
	EndContainer(),
	NWidget(WWT_PANEL, Colours::Red),
		NWidget(NWID_VERTICAL), SetPIP(0, WidgetDimensions::unscaled.vsep_wide, 0), SetPadding(WidgetDimensions::unscaled.modalpopup),
			NWidget(WWT_EMPTY, Colours::Invalid, WID_RL_TEXT), SetMinimalSize(300, 0), SetFill(1, 1),
			NWidget(NWID_HORIZONTAL, NWidContainerFlag::EqualSize), SetPIP(0, WidgetDimensions::unscaled.hsep_wide, 0),
				NWidget(WWT_PUSHTXTBTN, Colours::Yellow, WID_RL_LOAD), SetMinimalSize(71, 12), SetFill(1, 1), SetStringTip(STR_RECOVERY_LOST_LOAD),
				NWidget(WWT_PUSHTXTBTN, Colours::Yellow, WID_RL_MENU), SetMinimalSize(71, 12), SetFill(1, 1), SetStringTip(STR_RECOVERY_LOST_MENU),
			EndContainer(),
		EndContainer(),
	EndContainer(),
};

/** Window that ends the game after a failed recovery. */
struct RecoveryLostWindow : Window {
	RecoveryLostWindow(WindowDesc &desc, Window *parent) : Window(desc)
	{
		this->parent = parent;
		this->InitNested(RWN_LOST);
	}

	void UpdateWidgetSize(WidgetID widget, Dimension &size, [[maybe_unused]] const Dimension &padding, [[maybe_unused]] Dimension &fill, [[maybe_unused]] Dimension &resize) override
	{
		if (widget == WID_RL_TEXT) size.height = GetStringHeight(GetString(STR_RECOVERY_LOST_TEXT, _local_company), size.width);
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		if (widget == WID_RL_TEXT) DrawStringMultiLine(r, GetString(STR_RECOVERY_LOST_TEXT, _local_company), TextColour::White, {AlignmentH::Centre, AlignmentV::Middle});
	}

	void FindWindowPlacementAndResize(int, int, bool) override
	{
		/* Centre the window over the main window. */
		this->left = Clamp(this->parent->left + (this->parent->width / 2) - (this->width / 2), 0, _screen.width - this->width);
		this->top = Clamp(this->parent->top + (this->parent->height / 2) - (this->height / 2), 0, _screen.height - this->height);
		this->SetDirty();
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		switch (widget) {
			case WID_RL_LOAD:
				/* The game stays paused; when no savegame is loaded, trying to unpause shows this window again. */
				this->Close();
				ShowSaveLoadDialog(AbstractFileType::Savegame, SaveLoadOperation::Load);
				break;

			case WID_RL_MENU:
				_switch_mode = SwitchMode::Menu;
				break;
		}
	}
};

static WindowDesc _recovery_lost_desc(
	WindowPosition::Center, {}, 0, 0,
	WindowClass::Recovery, WindowClass::None,
	WindowDefaultFlag::Modal,
	_nested_recovery_lost_widgets
);

/** Show the progress of the recovery of the local company. */
void ShowRecoveryWindow()
{
	const RecoveryProgress *progress = GetLocalRecovery();
	if (progress == nullptr) return;

	if (IsRecoveryLost(*progress)) {
		ShowRecoveryLostWindow();
	} else {
		AllocateWindowDescFront<RecoveryWindow>(_recovery_desc, RWN_PROGRESS);
	}
}

/** Show that the recovery of the local company has failed. */
void ShowRecoveryLostWindow()
{
	Window *parent = GetMainWindow();
	if (parent == nullptr) return;

	CloseWindowByClass(WindowClass::Recovery);
	new RecoveryLostWindow(_recovery_lost_desc, parent);
}

/** Show the state of the recovery after starting or loading a game. */
void ShowRecoveryOnGameStart()
{
	const RecoveryProgress *progress = GetLocalRecovery();
	if (progress == nullptr) return;

	if (IsRecoveryLost(*progress)) Command<Commands::Pause>::Post(PauseMode::Normal, true);
	ShowRecoveryWindow();
}
