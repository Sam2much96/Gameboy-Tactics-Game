class_name InputActions
extends RefCounted

## Names of the gameplay actions declared in project.godot's [input] section.
## Scripts reference these constants instead of repeating string literals, and
## rebinding a control is a project-settings change rather than a code edit.
## The engine's built-in ui_* actions stay reserved for native Control focus
## navigation; these are the game's own d-pad/confirm/menu actions.

const CURSOR_UP := &"cursor_up"
const CURSOR_DOWN := &"cursor_down"
const CURSOR_LEFT := &"cursor_left"
const CURSOR_RIGHT := &"cursor_right"
const CONFIRM := &"confirm"

const MENU_TOGGLE := &"menu_toggle"
const DIALOGUE_TOGGLE := &"dialogue_toggle"
