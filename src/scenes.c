/**
 * @file: scenes.c
 * @desc: Scene management system implementation
 * @auth: James Farrelly (C24402114)
 */

#include <scenes.h>
#include <strings.h>
#include <display.h>
#include <debug.h>

#include <notes.h>
#include <music.h>
#include <game_config.h>

static scene *s_current_scene; /* NULL until the first change_scene */

void step_scenes(const input_status *const input)
{
    if (!s_current_scene)
        return;

    s_current_scene->step(input);
}

void change_scene(scene *scene)
{
    if (s_current_scene != scene)
    {
        DBG_INFO("Changing scene");
        s_current_scene = scene;
        s_current_scene->on_change();
    }
}

bool step_options(const input_status *const input, uint8_t num_options, uint8_t *selected_option)
{
    if (input->trigger & BUTTON_UP)
    {
        if (*selected_option == 0)
            *selected_option = num_options - 1;
        else
            --*selected_option;

        DBG_DEBUG("Option navigated up to %d", *selected_option);
        play_sound_effect(MOVE_SOUND_NOTE, MOVE_SOUND_MS);

        return true;
    }
    else if (input->trigger & BUTTON_DOWN)
    {
        if (*selected_option == num_options - 1)
            *selected_option = 0;
        else
            ++*selected_option;

        DBG_DEBUG("Option navigated down to %d", *selected_option);
        play_sound_effect(MOVE_SOUND_NOTE, MOVE_SOUND_MS);

        return true;
    }

    return false;
}
