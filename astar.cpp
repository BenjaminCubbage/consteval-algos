#include <algorithm>
#include <array>
#include <assert.h>
#include <functional>
#include <iostream>
#include <stdexcept>

/*
 * This is a HORRIBLE implementation of the A* algorithm.
 *
 * It is so horrible mostly because I am a bit lazy sometimes,
 * and also because I'm doing everything with fixed-sized arrays.
 * In C++20, standard lib dequeues and maps aren't constexpr yet.
 *
 * Instead of a queue, I just sort the entire array every time
 * I need a new item, which is very slow. Any maze beyond a 6x6
 * is noticeably slow.
 *
 * However, one could also argue that because it is evaluated at
 * compile-time, it is actually infinitely _fast_. Well, try
 * explaining that to the developer who has to wait for it to
 * compile...
 */

/*
 * Template array helpers
 */

template<
	class T, 
	size_t N, 
	class KeyEqual = std::equal_to<T>>
consteval bool has_record(std::array<T, N>& arr, const T& record) {
	for (const T& t : arr)
		if (KeyEqual{}(t, record))
			return true;
	return false;
}

template<
	class T,
	size_t N,
	class KeyEqual = std::equal_to<T>>
consteval T& get_record(std::array<T, N>& arr, const T& record) {
	for (T& t : arr)
		if (KeyEqual{}(t, record))
			return t;
	throw std::invalid_argument("No such record");
}


template<
	class T,
	size_t N,
	class IsFree = decltype([] (const T& t) { return !t; })>
consteval T& get_free_record(std::array<T, N>& arr) {
	for (T& t : arr)
		if (IsFree{}(t))
			return t;
	throw std::invalid_argument("No free records available");
}

template<
	class T,
	size_t N,
	class Comparator = std::less<T>>
consteval void sort_records(std::array<T, N>& arr) {
	std::sort(arr.begin(), arr.end(), Comparator{});	
}

/*
 * A* algorithm structures
 */

struct Entry {
	bool live{};

	size_t x{};
	size_t y{};

	size_t parentX{};
	size_t parentY{};

	size_t g{};
	size_t h{};

	constexpr bool operator<(const Entry& other) const {
		return live == other.live
			? (g + h) < (other.g + other.h)
			: live;
	}

	constexpr bool operator==(const Entry& other) const {
		return (live == other.live) && (x == other.x) && (y == other.y);
	}

	constexpr operator bool() const {
		return live;
	}
};

template<size_t Width, size_t Height>
requires (Width > 0 && Height > 0)
struct AStar {
	size_t goalX{};
	size_t goalY{};
	std::array<bool, Width * Height> walls{};

	std::array<Entry, Width * Height> open_entries{};
	std::array<Entry, Width * Height> closed_entries{};
};

/*
 * Algorithm
 */

consteval size_t taxicab_heuristic(size_t x1, size_t y1, size_t x2, size_t y2) {
	return (
		(x1 > x2 ? (x1 - x2) : (x2 - x1)) + 
		(y1 > y2 ? (y1 - y2) : (y2 - y1)));
}

template<size_t Width, size_t Height>
consteval bool is_wall(AStar<Width, Height>& astar, size_t x, size_t y) {
	return astar.walls[x + y * Width];
}

template<size_t Width, size_t Height>
consteval void visit_neighbor(AStar<Width, Height>& astar, const Entry& entry, size_t x, size_t y) {
	assert(entry.x - x == 1 || entry.x - x == size_t(-1) || entry.x == x);
	assert(entry.y - y == 1 || entry.y - y == size_t(-1) || entry.y == y);

	if (x >= Width || y >= Height || is_wall(astar, x, y) || has_record(astar.closed_entries, entry))
		return;

	const size_t distance = taxicab_heuristic(x, y, astar.goalX, astar.goalY);

	Entry neighbor{
		.live = true,
		.x = x,
		.y = y,
		.parentX = entry.x,
		.parentY = entry.y,
		.g = entry.g + 1,
		.h = distance
	};

	if (has_record<Entry, Width * Height>(astar.open_entries, neighbor)) {
		Entry& existing_neighbor = get_record(astar.open_entries, neighbor); 
	
		if (neighbor < existing_neighbor)
			existing_neighbor = neighbor;
	} else {
		get_free_record(astar.open_entries) = neighbor;
	}
}

template<size_t Width, size_t Height>
consteval bool process_next_entry(AStar<Width, Height>& astar) {
	sort_records(astar.open_entries);
	Entry& entry = astar.open_entries[0];

	if (!entry.live || (entry.x == astar.goalX && entry.y == astar.goalY))
		return true;

	visit_neighbor(astar, entry, entry.x + 1, entry.y);
	visit_neighbor(astar, entry, entry.x - 1, entry.y);
	visit_neighbor(astar, entry, entry.x, entry.y + 1);
	visit_neighbor(astar, entry, entry.x, entry.y - 1);

	get_free_record(astar.closed_entries) = entry;
	entry.live = false;

	return false;
}

/*
 * This returns an array of booleans representing the shortest
 * path to the goal, if one is available.
 */
template<size_t Width, size_t Height>
consteval std::array<bool, Width * Height>
shortest_path(
	std::pair<size_t, size_t> start, 
	std::pair<size_t, size_t> end,
	std::array<bool, Width * Height> walls) {
	assert(start.first < Width && start.second < Height);
	assert(end.first < Width   && end.second   < Height);

	AStar<Width, Height> astar{
		.goalX = end.first,
		.goalY = end.second,
		.walls = walls
	};

	astar.open_entries[0] = {
		.live = true,
		.x = start.first,
		.y = start.second,
		.parentX = size_t(-1),
		.parentY = size_t(-1),
		.g = 0,
		.h = taxicab_heuristic(
			start.first, 
			start.second, 
			end.first, 
			end.second)
	};

	for (;;)
		if (process_next_entry(astar))
			break;

	std::array<bool, Width * Height> path;
	Entry* entry = &astar.open_entries[0];

	/*
	 * If no solution was found then we return an array of zeroes
	 * (no path)
	 *
	 * This is horrendously inefficient, but so is the rest of this
	 * implementation :p
	 */
	if (!entry->live)
		return path;

	for(;;) {
		path[entry->x + entry->y * Width] = true;

		if (entry->parentX == size_t(-1))
			break;

		entry = &get_record(astar.closed_entries, Entry{
			.live = true,
			.x = entry->parentX,
			.y = entry->parentY
		});	
	}

	return path;
}

int main() {
	constexpr size_t MazeWidth  = 12;
	constexpr size_t MazeHeight = 12;
	const auto path = shortest_path<MazeWidth, MazeHeight>({ 0, 0 }, { 11, 11 }, {
		0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
		0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0
	});

	for (size_t y{}; y < MazeHeight; ++y) {
		for (size_t x{}; x < MazeWidth; ++x)
			std::cout << path[x + y * MazeHeight] << " ";

		std::cout << std::endl;
	}
}
