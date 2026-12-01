class_name MenuCommands
extends RefCounted

## Shared names for the battle menu's commands. The custom input action names
## live in InputActions so every script references one definition; the actual
## key bindings are declared in project.godot's [input] section.

## Command ids emitted by UIPanel.action_chosen and matched by BattleManager.
const ATTACK := "attack"
const MAGIC := "magic"
const END_TURN := "end"
const ACTIONS: Array[String] = [ATTACK, MAGIC, END_TURN]
