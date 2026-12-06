
// metzler_editor_tools.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <SDL2/SDL_events.h>
#include <stdbool.h>

typedef enum {
    TOOL_SELECT,
    TOOL_MOVE,
    TOOL_CREATE_LINE,
    TOOL_HEIGHT,
    TOOL_TEXTURE,
    TOOL_ACTOR
} EditorTool;

extern EditorTool g_editor_tool;

void EditorTools_Init(void);
void EditorTools_Shutdown(void);
void EditorTools_HandleEvent(const SDL_Event* e);
void EditorTools_Update(float dt);

extern bool s_creating_line;
extern int  s_line_start_vertex;
