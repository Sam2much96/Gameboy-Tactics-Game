class_name MapCode
extends RefCounted

## Map passwords: a whole CustomMap packed into capital letters A-Z, so a
## player can show the code to a friend, who types it on the WriterUI
## keyboard to get exactly the same map. Lowercase is read as uppercase,
## and spaces are ignored, so "abc def" and "ABCDEF" are the same code.
##
## The map is first written as bits, then every 14 bits become 3 letters
## (26 x 26 x 26 = 17576 is just over 2^14 = 16384), which is close to the
## most a letter can carry. The bits, in order:
##
##   version         2   VERSION, so the format can change later
##   theme           2   CustomMap.MapTheme
##   width, height   4+4 each side minus CustomMap.MIN_SIDE
##   terrain         1 + the rocks, in whichever of two layouts is shorter:
##                       0: one bit per cell
##                       1: rock count, then each rock's distance from the
##                          previous one (Rice-coded, k in 2 bits) - short
##                          for the usual mostly-open map
##   hero            cell index (B bits, enough for width x height)
##   monsters        3 bits (count - 1), then a cell index each
##   chest           1 bit (has one), then its cell index
##   checksum        6 bits (CRC-6 of everything above), to catch typos
##
## then zero bits up to the next multiple of 14.

const VERSION := 0
const LETTERS := "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
const CHUNK_BITS := 14
const CHUNK_LETTERS := 3
const CHECKSUM_BITS := 6

## Why the last decode() call failed ("" when it worked).
static var last_error := ""


## The map's code, without spaces. Check map.problems() first: a map that
## cannot be played still encodes, but will not decode.
static func encode(map: CustomMap) -> String:
	var bits := _Bits.new()
	bits.write(VERSION, 2)
	bits.write(int(map.theme), 2)
	bits.write(map.size.x - CustomMap.MIN_SIDE, 4)
	bits.write(map.size.y - CustomMap.MIN_SIDE, 4)

	var index_bits := _bits_for(map.cell_count())
	var bitmap := _terrain_bitmap(map)
	var sparse := _terrain_sparse(map)
	if sparse.size() < bitmap.size():
		bits.write(1, 1)
		bits.append(sparse)
	else:
		bits.write(0, 1)
		bits.append(bitmap)

	bits.write(map.index_of(map.hero), index_bits)
	bits.write(map.monsters.size() - 1, 3)
	for monster in map.monsters:
		bits.write(map.index_of(monster), index_bits)
	bits.write(1 if map.has_chest() else 0, 1)
	if map.has_chest():
		bits.write(map.index_of(map.chest), index_bits)
	bits.write(_crc6(bits.data), CHECKSUM_BITS)

	while bits.data.size() % CHUNK_BITS != 0:
		bits.data.append(0)
	var code := ""
	for start in range(0, bits.data.size(), CHUNK_BITS):
		var value := 0
		for i in CHUNK_BITS:
			value = (value << 1) | bits.data[start + i]
		code += LETTERS[value / 676] + LETTERS[(value / 26) % 26] + LETTERS[value % 26]
	return code


## The code split into groups of 3 letters, for showing on screen.
static func pretty(code: String, group := CHUNK_LETTERS) -> String:
	var clean := normalize(code)
	var parts := PackedStringArray()
	for start in range(0, clean.length(), group):
		parts.append(clean.substr(start, group))
	return " ".join(parts)


## The code as decode() reads it: uppercase, spaces removed.
static func normalize(code: String) -> String:
	return code.to_upper().replace(" ", "").strip_edges()


## The map a code stands for, or null with last_error set when the code is
## mistyped or not a map code.
static func decode(code: String) -> CustomMap:
	last_error = ""
	var clean := normalize(code)
	if clean.is_empty():
		return _fail("NO CODE TYPED")
	if clean.length() % CHUNK_LETTERS != 0:
		return _fail("CODE LENGTH IS WRONG")

	var bits := _Bits.new()
	for start in range(0, clean.length(), CHUNK_LETTERS):
		var value := 0
		for i in CHUNK_LETTERS:
			var digit := LETTERS.find(clean[start + i])
			if digit < 0:
				return _fail("CODE IS LETTERS ONLY")
			value = value * 26 + digit
		if value >= 1 << CHUNK_BITS:
			return _fail("CODE IS MISTYPED")
		bits.write(value, CHUNK_BITS)

	var reader := _Reader.new(bits.data)
	if reader.read(2) != VERSION:
		return _fail("CODE IS MISTYPED")
	var theme := reader.read(2)
	if theme >= CustomMap.THEME_NAMES.size():
		return _fail("CODE IS MISTYPED")
	var board := Vector2i(reader.read(4), reader.read(4)) + Vector2i.ONE * CustomMap.MIN_SIDE
	if board.x > CustomMap.MAX_SIDE or board.y > CustomMap.MAX_SIDE:
		return _fail("CODE IS MISTYPED")
	var map := CustomMap.blank(theme as CustomMap.MapTheme, board)
	var cells := map.cell_count()
	var index_bits := _bits_for(cells)

	if reader.read(1) == 1:
		var count := reader.read(_bits_for(cells + 1))
		var k := reader.read(2)
		var index := -1
		for i in count:
			var gap := 0
			while reader.read(1) == 1:
				gap += 1 << k
				if reader.overrun:
					return _fail("CODE IS MISTYPED")
			gap += reader.read(k)
			index += gap + 1
			if index >= cells:
				return _fail("CODE IS MISTYPED")
			map.rocks[index] = 1
	else:
		for i in cells:
			map.rocks[i] = reader.read(1)

	var hero := reader.read(index_bits)
	var monster_count := reader.read(3) + 1
	var monster_cells: Array[int] = []
	for i in monster_count:
		monster_cells.append(reader.read(index_bits))
	var chest := -1
	if reader.read(1) == 1:
		chest = reader.read(index_bits)
	var checked := reader.position
	var checksum := reader.read(CHECKSUM_BITS)
	if reader.overrun or checksum != _crc6(bits.data.slice(0, checked)):
		return _fail("CODE IS MISTYPED")
	# Only zero padding may follow; anything else means extra letters.
	while reader.position < bits.data.size():
		if reader.read(1) != 0:
			return _fail("CODE IS MISTYPED")

	for index in [hero, chest] + monster_cells:
		if index >= cells:
			return _fail("CODE IS MISTYPED")
	map.hero = map.cell_of(hero)
	for index in monster_cells:
		var cell := map.cell_of(index)
		if cell in map.monsters or cell == map.hero:
			return _fail("CODE IS MISTYPED")
		map.monsters.append(cell)
	if chest >= 0:
		map.chest = map.cell_of(chest)
	var problem := map.problems()
	if not problem.is_empty():
		return _fail(problem)
	return map


static func _fail(reason: String) -> CustomMap:
	last_error = reason
	return null


## Bits needed for any value from 0 to count - 1 (at least 1).
static func _bits_for(count: int) -> int:
	var bits := 1
	while (1 << bits) < count:
		bits += 1
	return bits


static func _terrain_bitmap(map: CustomMap) -> PackedByteArray:
	var bits := _Bits.new()
	for i in map.cell_count():
		bits.write(map.rocks[i], 1)
	return bits.data


## The rocks as a count and the gaps between them, Rice-coded with the k
## (0-3) that comes out shortest.
static func _terrain_sparse(map: CustomMap) -> PackedByteArray:
	var rock_indices: Array[int] = []
	for i in map.cell_count():
		if map.rocks[i] == 1:
			rock_indices.append(i)
	var best := PackedByteArray()
	for k in 4:
		var bits := _Bits.new()
		bits.write(rock_indices.size(), _bits_for(map.cell_count() + 1))
		bits.write(k, 2)
		var previous := -1
		for index in rock_indices:
			var gap := index - previous - 1
			for i in gap >> k:
				bits.write(1, 1)
			bits.write(0, 1)
			bits.write(gap & ((1 << k) - 1), k)
			previous = index
		if best.is_empty() or bits.data.size() < best.size():
			best = bits.data
	return best


## CRC-6 (polynomial x^6 + x + 1) of a bit list.
static func _crc6(bits: PackedByteArray) -> int:
	var crc := 0
	for bit in bits:
		var top := ((crc >> 5) & 1) ^ bit
		crc = (crc << 1) & 0x3f
		if top == 1:
			crc ^= 0x03
	return crc


## A growing list of bits, most significant bit of each value first.
class _Bits:
	var data := PackedByteArray()

	func write(value: int, count: int) -> void:
		for i in range(count - 1, -1, -1):
			data.append((value >> i) & 1)

	func append(more: PackedByteArray) -> void:
		data.append_array(more)


## Reads values back from a bit list. Reading past the end gives zeros and
## sets `overrun`, so a too-short code fails its checksum instead of crashing.
class _Reader:
	var data: PackedByteArray
	var position := 0
	var overrun := false

	func _init(bits: PackedByteArray) -> void:
		data = bits

	func read(count: int) -> int:
		var value := 0
		for i in count:
			var bit := 0
			if position < data.size():
				bit = data[position]
			else:
				overrun = true
			value = (value << 1) | bit
			position += 1
		return value
