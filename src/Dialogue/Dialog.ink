// Gameboy Tactics: the story.
//
// Written in ink. The game reads it with its own small reader,
// scripts/core/ink_story.gd, which understands the parts used here: knots
// (=== name ===), one line of narration per line, {variable} inside a line,
// VAR, a tag on its own line (# name) and diverts (-> knot, -> END).
//
// Knots the game plays, each in the narration box (UI/NarrationUI.tscn):
//   intro        after START on the title screen. Its # ask_name tag opens
//                the name entry screen (UI/WriterUI.tscn); the name typed
//                there goes into player_name.
//   grassy_map,  when that map's battle begins. A map's knot is its file
//   desert_map,  name in Map/, in lowercase, without ".tscn".
//   water_map,
//   dungeon_map
//   game_won     when the boss on the last map falls.
//   game_over    when the player falls, after the defeat flashes and
//                before GAME OVER.
//
// Keep each line short: the narration box shows 6 rows of about 15 letters.

VAR player_name = "Hero"

-> intro

=== intro ===
The kingdom has gone quiet.
Monsters crawl up from the old dungeon, and no road is safe anymore.
At the edge of the last village, an old knight looks you over.
"So you are the one who answered the call. What do they call you?"
# ask_name
"{player_name}. A good name. Let the monsters learn it."
"Start on the grass plains, then cross the desert and the falls."
"The dungeon is last. Its Warden waits at the bottom."
-> END

=== grassy_map ===
The Grass Plains.
Wind runs through the tall grass, and something runs with it.
Monsters block the road south. {player_name} draws a sword.
Every step you take softens your next blow. Stand still to hit hardest.
One attack each turn. Make it count.
-> END

=== desert_map ===
The Desert.
The road gives way to sand. Old skulls bake in the sun.
Cacti and rocks wall off the way. Look for a path between them.
{player_name} wipes the sweat away. More monsters wait in the heat.
-> END

=== water_map ===
The Falls.
Past the desert, a river drops into a lake.
Water roars on both sides. Only the dry ground will hold you.
A great tree stands by the lake. Something glints at its roots.
The monsters here know every stone. {player_name} keeps to the path.
-> END

=== dungeon_map ===
The Dungeon.
The falls hid a stair. It leads down into the dark.
Stone platforms float over a bottomless pit, joined by narrow bridges.
On the far side, the Warden rises.
"Another hero? Come, {player_name}. The pit is always hungry."
Hurt it, and it gets angrier.
It will throw dark bolts, shake the stone, and drink your strength.
-> END

=== game_won ===
The Warden falls into the pit, and the dungeon goes silent.
{player_name} climbs back into the light.
Up in the village, the old knight smiles.
"The roads are safe again. Well done, {player_name}."
-> END

=== game_over ===
{player_name} falls to one knee. The sword slips away.
The monsters close in, and the world goes dark.
Far off, the old knight lowers his head.
"Rest, {player_name}. The kingdom will need you again."
-> END
