/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file recovery_widget.h Types related to the recovery widgets. */

#ifndef WIDGETS_RECOVERY_WIDGET_H
#define WIDGETS_RECOVERY_WIDGET_H

/** Widgets of the #RecoveryWindow class. */
enum RecoveryWidgets : WidgetID {
	WID_R_CAPTION, ///< Caption of the window.
	WID_R_PROGRESS, ///< The goals and the time left.
};

/** Widgets of the #RecoveryLostWindow class. */
enum RecoveryLostWidgets : WidgetID {
	WID_RL_TEXT, ///< Explanation of what happened.
	WID_RL_LOAD, ///< Button to load a savegame.
	WID_RL_MENU, ///< Button to go to the main menu.
};

#endif /* WIDGETS_RECOVERY_WIDGET_H */
