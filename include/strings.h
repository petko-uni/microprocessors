#ifndef STRINGS_H_
#define STRINGS_H_

#define LEN(x) (sizeof(x) - 1)                 // Helper macro to get the length of a string literal at compile time (without null terminator)
#define STRING(x) STR_##x, STR_##x##_LEN       // Helper macro to expand to "string, string_length" for use in parameter lists

// ===== Mode select option labels =====

#define STR_SELECT_CURRENT_OPTION     ">"     // Text label for the current selected option
#define STR_SELECT_CURRENT_OPTION_LEN LEN(STR_SELECT_CURRENT_OPTION) // Length of the current selected option label

#define STR_MODE_SELECT_EASY       "Easy"      // Text label for the "Easy" game mode option
#define STR_MODE_SELECT_EASY_LEN   LEN(STR_MODE_SELECT_EASY)   // Length of the "Easy" game mode option label

#define STR_MODE_SELECT_MEDIUM     "Medium"    // Text label for the "Medium" game mode option
#define STR_MODE_SELECT_MEDIUM_LEN LEN(STR_MODE_SELECT_MEDIUM) // Length of the "Medium" game mode option label

#define STR_MODE_SELECT_HARD       "Hard"      // Text label for the "Hard" game mode option
#define STR_MODE_SELECT_HARD_LEN   LEN(STR_MODE_SELECT_HARD)   // Length of the "Hard" game mode option label

#define STR_MODE_SELECT_ENDLESS       "Endless"    // Text label for the "Endless" game mode option
#define STR_MODE_SELECT_ENDLESS_LEN   LEN(STR_MODE_SELECT_ENDLESS) // Length of the "Endless" game mode option label

#define STR_MODE_SELECT_RANDOM       "Random"    // Text label for the "Random" game mode option
#define STR_MODE_SELECT_RANDOM_LEN   LEN(STR_MODE_SELECT_RANDOM) // Length of the "Random" game mode option label

#define STR_MODE_SELECT_RETURN       "Return"    // Text label for the "Return" option that goes back to the main menu
#define STR_MODE_SELECT_RETURN_LEN   LEN(STR_MODE_SELECT_RETURN) // Length of the "Return" option label


// ===== Home menu strings =====

#define STR_MENU_TITLE_TOP        "DUNGEON"    // Top line of the game title on the home menu ("DUNGEON")
#define STR_MENU_TITLE_TOP_LEN    LEN(STR_MENU_TITLE_TOP) // Length of the top title line

#define STR_MENU_TITLE_BOTTOM     "CRAWLER"    // Bottom line of the game title on the home menu ("CRAWLER")
#define STR_MENU_TITLE_BOTTOM_LEN LEN(STR_MENU_TITLE_BOTTOM) // Length of the bottom title line

#define STR_MENU_PLAY             ">Play<"     // Label for the play button on the home menu (shown as ">Play<")
#define STR_MENU_PLAY_LEN         LEN(STR_MENU_PLAY) // Length of the play button label

#define STR_MENU_BEST             "Best:"     // Label for the best score on the home menu
#define STR_MENU_BEST_LEN         LEN(STR_MENU_BEST) // Length of the best score label

#define STR_MENU_HELP       "Down: help"       // Home menu hint for the help screen
#define STR_MENU_HELP_LEN   LEN(STR_MENU_HELP) // Length of "Down: help"

#define STR_MENU_AUTHOR_L1        "Nikita Petko"    // Author name line 1
#define STR_MENU_AUTHOR_L1_LEN    LEN(STR_MENU_AUTHOR_L1) // Length of the author name line 1

#define STR_MENU_AUTHOR_L2        "C24402114 (TU857)"    // Author name line 2
#define STR_MENU_AUTHOR_L2_LEN    LEN(STR_MENU_AUTHOR_L2) // Length of the author name line 2


// ===== Mode select header =====

#define STR_MODE_SELECT_TITLE     "Game Mode"  // Header text shown at the top of the mode select screen
#define STR_MODE_SELECT_TITLE_LEN LEN(STR_MODE_SELECT_TITLE) // Length of the mode select header text


// ===== Shared description fragments (used in mode descriptions) =====

#define STR_DESC_LOTS_OF_COINS      "Lots of coins,"   // Description fragment: generous amount of coins
#define STR_DESC_LOTS_OF_COINS_LEN  LEN(STR_DESC_LOTS_OF_COINS) // Length of the "Lots of coins," description fragment

#define STR_DESC_REDUCED_COINS      "Reduced coins,"   // Description fragment: reduced amount of coins
#define STR_DESC_REDUCED_COINS_LEN  LEN(STR_DESC_REDUCED_COINS) // Length of the "Reduced coins," description fragment

#define STR_DESC_LOTS_OF_TIME       "lots of time!"    // Description fragment: plenty of time available
#define STR_DESC_LOTS_OF_TIME_LEN   LEN(STR_DESC_LOTS_OF_TIME) // Length of the "lots of time!" description fragment

#define STR_DESC_REDUCED_TIME       "reduced time!"    // Description fragment: time limit is reduced
#define STR_DESC_REDUCED_TIME_LEN   LEN(STR_DESC_REDUCED_TIME) // Length of the "reduced time!" description fragment

#define STR_DESC_NO_TIME_LIMIT      "no time limit!"   // Description fragment: no time limit in this mode
#define STR_DESC_NO_TIME_LIMIT_LEN  LEN(STR_DESC_NO_TIME_LIMIT) // Length of the "no time limit!" description fragment

#define STR_DESC_RANDOM_COINS       "Random coins,"    // Description fragment: random coin distribution
#define STR_DESC_RANDOM_COINS_LEN   LEN(STR_DESC_RANDOM_COINS) // Length of the "Random coins," description fragment

#define STR_DESC_RANDOM_TIME_LIMIT      "random time limit!"   // Description fragment: random time limit
#define STR_DESC_RANDOM_TIME_LIMIT_LEN  LEN(STR_DESC_RANDOM_TIME_LIMIT) // Length of the "random time limit!" description fragment

#define STR_DESC_RETURN_TO_MENU      "Return to menu"  // Description line for the "Return" menu option
#define STR_DESC_RETURN_TO_MENU_LEN  LEN(STR_DESC_RETURN_TO_MENU) // Length of the "Return to menu" description line

// ===== Infobox / HUD strings =====

#define STR_INFOBOX_COINS_SEPARATOR  "/"          // Separator between current coins and target coins (e.g., "1/5")
#define STR_INFOBOX_COINS_SEPARATOR_LEN LEN(STR_INFOBOX_COINS_SEPARATOR) // Length of the coins separator string

#define STR_INFOBOX_TITLE_BEST    "Best"       // Label over the best score, in Endless
#define STR_INFOBOX_TITLE_BEST_LEN LEN(STR_INFOBOX_TITLE_BEST) // Length of the best score label


// ===== Pause menu =====

#define STR_PAUSE_TITLE            "Paused"    // Title text for the pause menu
#define STR_PAUSE_TITLE_LEN        LEN(STR_PAUSE_TITLE) // Length of the pause menu title text

#define STR_PAUSE_OPTION_RESUME    "Resume"    // Pause menu option: resume the game
#define STR_PAUSE_OPTION_RESUME_LEN LEN(STR_PAUSE_OPTION_RESUME) // Length of the "Resume" option label

#define STR_PAUSE_OPTION_MAP       "View map" // Pause menu option: show the full map, once found
#define STR_PAUSE_OPTION_MAP_LEN   LEN(STR_PAUSE_OPTION_MAP) // Length of the "View map" option label

#define STR_PAUSE_OPTION_RESTART   "Restart"  // Pause menu option: restart the current run
#define STR_PAUSE_OPTION_RESTART_LEN LEN(STR_PAUSE_OPTION_RESTART) // Length of the "Restart" option label

#define STR_PAUSE_OPTION_HOME_MENU "Home Menu" // Pause menu option: return to the home menu
#define STR_PAUSE_OPTION_HOME_MENU_LEN LEN(STR_PAUSE_OPTION_HOME_MENU) // Length of the "Home Menu" option label

// ===== Full map =====

#define STR_MAP_CLOSE     "Enter:back"        // Shown under the full map
#define STR_MAP_CLOSE_LEN LEN(STR_MAP_CLOSE) // Length of the full map prompt

// ===== Status menu (game_menu.c) =====

#define STR_STATUS_YOU                "You"             // Status screen label: "You"
#define STR_STATUS_YOU_LEN            LEN(STR_STATUS_YOU) // Length of "You"

#define STR_STATUS_WIN                "Win"             // Status screen label for a win
#define STR_STATUS_WIN_LEN            LEN(STR_STATUS_WIN) // Length of "Win"

#define STR_STATUS_LOSE               "Lose"            // Status screen label for a loss
#define STR_STATUS_LOSE_LEN           LEN(STR_STATUS_LOSE) // Length of "Lose"

#define STR_STATUS_PRESS_ENTER_LINE1  "Press enter to" // First line of prompt to return to home
#define STR_STATUS_PRESS_ENTER_LINE1_LEN LEN(STR_STATUS_PRESS_ENTER_LINE1) // Length of "Press enter to"

#define STR_STATUS_PRESS_ENTER_LINE2  "return to home." // Second line of prompt to return to home
#define STR_STATUS_PRESS_ENTER_LINE2_LEN LEN(STR_STATUS_PRESS_ENTER_LINE2) // Length of "return to home."

// ===== End screen =====

#define STR_END_WIN     "You Win!"       // End screen win message
#define STR_END_WIN_LEN LEN(STR_END_WIN) // Length of the end screen win message

#define STR_END_LOSE     "You Lose"        // End screen lose message
#define STR_END_LOSE_LEN LEN(STR_END_LOSE) // Length of the end screen lose message

#define STR_END_WIN_SUB     "All coins found!"   // End screen win subtitle
#define STR_END_WIN_SUB_LEN LEN(STR_END_WIN_SUB) // Length of the end screen win subtitle

#define STR_END_LOSE_SUB     "Time's up!"          // End screen lose subtitle
#define STR_END_LOSE_SUB_LEN LEN(STR_END_LOSE_SUB) // Length of the end screen lose subtitle

#define STR_END_PROMPT     "Press enter"       // End screen prompt
#define STR_END_PROMPT_LEN LEN(STR_END_PROMPT) // Length of the end screen prompt

// ===== Mute, best floor and run summary =====

#define STR_PAUSE_OPTION_MUTE       "Mute"
#define STR_PAUSE_OPTION_MUTE_LEN   LEN(STR_PAUSE_OPTION_MUTE)
#define STR_PAUSE_OPTION_UNMUTE     "Unmute"
#define STR_PAUSE_OPTION_UNMUTE_LEN LEN(STR_PAUSE_OPTION_UNMUTE)

#define STR_MENU_FLOOR     "Floor" // Deepest Endless floor, beside the best score
#define STR_MENU_FLOOR_LEN LEN(STR_MENU_FLOOR)

#define STR_END_HURT      "Hurt" // Lives lost
#define STR_END_HURT_LEN  LEN(STR_END_HURT)
#define STR_END_COMBO     "Combo" // Longest coin streak
#define STR_END_COMBO_LEN LEN(STR_END_COMBO)

// ===== Quitting early =====

#define STR_PAUSE_OPTION_QUIT     "Quit" // Pause menu option: give up the run
#define STR_PAUSE_OPTION_QUIT_LEN LEN(STR_PAUSE_OPTION_QUIT)

#define STR_END_QUIT          "You Quit"
#define STR_END_QUIT_LEN      LEN(STR_END_QUIT)
#define STR_END_QUIT_SUB      "Maybe next time!"
#define STR_END_QUIT_SUB_LEN  LEN(STR_END_QUIT_SUB)
#define STR_END_ENDED_SUB     "Run ended!" // Endless, stopped by the player
#define STR_END_ENDED_SUB_LEN LEN(STR_END_ENDED_SUB)

#endif // !STRINGS_H_
