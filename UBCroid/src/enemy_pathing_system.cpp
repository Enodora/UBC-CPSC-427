#include "enemy_pathing_system.hpp"
#include "common.hpp"
#include "world_init.hpp"
#include "world_system.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <queue>
#include <unordered_set>
#include <vector>

using glm::ivec2;
using std::queue;
using std::vector;

// Manhattan distance between two grid cells
uint manhattanDistance(const ivec2& a, const ivec2& b) { return abs(a.x - b.x) + abs(a.y - b.y); }

// Inflate the walls to avoid clipping issues
int inflationCellsX = (int)ceil((INVADER_BB_WIDTH / 2.0f) / ENV_BLOCK_WIDTH_PX);
int inflationCellsY = (int)ceil((INVADER_BB_HEIGHT / 2.0f) / ENV_BLOCK_HEIGHT_PX);

int wallOffset = 14;

// A* search routine that returns a path from start to goal.
bool aStarSearch(const vector<vector<bool>>& walkable, const ivec2& start, const ivec2& goal,
	int cols, int rows, vector<ivec2>& path, std::function<uint(const ivec2&)> hFunc)
{
	Player& player = registry.players.get(registry.players.entities[0]);
	if (!player.visible)
		return false;

	// Priority queue ordered by F (lowest first)
	auto cmp = [](const Node& a, const Node& b) { return a.F > b.F; };
	std::priority_queue<Node, vector<Node>, decltype(cmp)> openList(cmp);
	vector<ivec2> closedList; // stores visited positions

	uint startH = hFunc(start);
	openList.push(Node(start, ivec2(-1, -1), 0, startH));
	std::unordered_map<int, Node> allNodes; // key: y*cols+x

	auto posKey = [cols](const ivec2& pos) -> int { return pos.y * cols + pos.x; };

	while (!openList.empty()) {
		Node current = openList.top();
		openList.pop();

		// Skip if already visited.
		if (std::find(closedList.begin(), closedList.end(), current.position) != closedList.end())
			continue;
		closedList.push_back(current.position);
		allNodes[posKey(current.position)] = current;

		if (current.position == goal) {
			// Reconstruct path.
			vector<ivec2> revPath;
			Node node = current;
			while (!(node.parent.x == -1 && node.parent.y == -1)) {
				revPath.push_back(node.position);
				node = allNodes[posKey(node.parent)];
			}
			revPath.push_back(start);
			std::reverse(revPath.begin(), revPath.end());
			path = revPath;
			return true;
		}

		// 8-directional moves.
		vector<ivec2> directions = { ivec2(-1, 0), ivec2(1, 0), ivec2(0, -1), ivec2(0, 1),
			ivec2(-1, -1), ivec2(1, -1), ivec2(-1, 1), ivec2(1, 1) };

		for (const ivec2& dir : directions) {
			ivec2 neighborPos = current.position + dir;
			if (neighborPos.x < 0 || neighborPos.x >= cols || neighborPos.y < 0
				|| neighborPos.y >= rows)
				continue;
			if (!walkable[neighborPos.y][neighborPos.x])
				continue;
			if (std::find(closedList.begin(), closedList.end(), neighborPos) != closedList.end())
				continue;

			uint tentativeG = current.G + 1;
			uint neighborH = hFunc(neighborPos);
			Node neighborNode(neighborPos, current.position, tentativeG, neighborH);
			openList.push(neighborNode);
		}
	}
	return false;
}

void EnemyPathFindingSystem::step(std::vector<vec2> env_positions, std::vector<vec2> env_sizes)
{
	// Determine grid dimensions.
	int cols = WINDOW_WIDTH_PX / ENV_BLOCK_WIDTH_PX;
	int rows = WINDOW_HEIGHT_PX / ENV_BLOCK_HEIGHT_PX;

	// Build a base walkable grid.
	vector<vector<bool>> baseWalkable(rows, vector<bool>(cols, true));
	// Mark environment obstacles.
	for (size_t i = 0; i < env_positions.size(); i++) {
		vec2 envPos = env_positions[i];
		vec2 envSize = env_sizes[i];

		ivec2 cell = gridCoordFromPosition(envPos);

		if (cell.x >= 0 && cell.x < cols && cell.y >= 0 && cell.y < rows) {
			baseWalkable[cell.y][cell.x] = false;
		}
	}

	// A* for enemy tracking
	// Make sure there is at least one player.
	if (registry.players.entities.empty())
		return;

	// std::cout << "Found Path: " << foundPath << std::endl;

	Entity playerEntity = registry.players.entities[0];
	Motion& playerMotion = registry.motions.get(playerEntity);

	ivec2 goalCell = gridCoordFromPosition(playerMotion.position);

	for (Entity enemy : registry.enemies.entities) {
		Enemy& enemyData = registry.enemies.get(enemy);
		if (enemyData.biome != WorldSystem::biome) {
			continue;
		}
		// If not tracking then dont do tracking
		if (!enemyData.has_tracking)
			continue;

		Motion& enemyMotion = registry.motions.get(enemy);
		ivec2 startCell = gridCoordFromPosition(enemyMotion.position);

		// Copy base grid and mark start and goal as walkable.
		vector<vector<bool>> enemyWalkable = baseWalkable;
		enemyWalkable[startCell.y][startCell.x] = true;
		enemyWalkable[goalCell.y][goalCell.x] = true;

		// basically this checks if theres already a path
		// if there is a path and time has not ended then use it
		// else recalc with a*
		float currentTime = accumulated_ms;
		if (currentTime - enemyData.lastPathUpdate >= 1000.f || enemyData.cachedPath.empty()) {
			vector<ivec2> path;
			auto enemyHeuristic
				= [goalCell](const ivec2& pos) -> uint { return manhattanDistance(pos, goalCell); };
			bool foundPath
				= aStarSearch(enemyWalkable, startCell, goalCell, cols, rows, path, enemyHeuristic);
			if (foundPath && path.size() > 1) {
				enemyData.cachedPath = path;
				enemyData.lastPathUpdate = currentTime;
			} else {
				enemyData.cachedPath.clear();
			}
		}

		if (!enemyData.cachedPath.empty() && enemyData.cachedPath.size() > 1) {
			ivec2 nextCell = enemyData.cachedPath[1];
			// std::cout << "Next cell: " << nextCell.x << ", " << nextCell.y << std::endl;
			vec2 targetPos = gridCellCenter(vec2(nextCell.x, nextCell.y));
			vec2 direction = targetPos - enemyMotion.position;
			float dist = glm::length(direction);
			vec2 adjustment(0.0f, 0.0f);

			// If the next cell is near a cell then add some off set to avoid clipping issues
			// push the target in the opposite direction of the wall
			if (nextCell.x > 0 && !baseWalkable[nextCell.y][nextCell.x - 1])
				adjustment.x += wallOffset;
			if (nextCell.x < cols - 1 && !baseWalkable[nextCell.y][nextCell.x + 1])
				adjustment.x -= wallOffset;
			if (nextCell.y > 0 && !baseWalkable[nextCell.y - 1][nextCell.x])
				adjustment.y += wallOffset;
			if (nextCell.y < rows - 1 && !baseWalkable[nextCell.y + 1][nextCell.x])
				adjustment.y -= wallOffset;

			targetPos += adjustment;

			if (dist > 0.1f) {
				enemyMotion.velocity = glm::normalize(direction) * 100.0f;
			} else {
				enemyMotion.velocity = vec2(0, 0);
			}

			// only go to next step if prev step is done
			if (dist < 5.0f) {
				enemyData.cachedPath.erase(enemyData.cachedPath.begin());
			}

		} else {
			enemyMotion.velocity = vec2(0, 0);
		}
	}

	// A* for projectile tracking
	ivec2 bossCell;
	bool bossFound = false;
	for (Entity boss : registry.bosses.entities) {
		Motion& bossMotion = registry.motions.get(boss);
		bossCell = gridCoordFromPosition(bossMotion.position);
		bossFound = true;
	}
	if (!bossFound) {
		// delete all tracking projectiles
		return;
	}
	// No boss found; skip projectile tracking.
	// tracking should only be done for boss projectile
	// REMOVE THIS IF WE WANT TO HAVE TRACKING FOR NON-BOSS PROJECTILES

	for (Entity proj : registry.projectiles.entities) {
		Projectile& projData = registry.projectiles.get(proj);
		if (!projData.has_tracking)
			continue;

		Motion& projMotion = registry.motions.get(proj);
		ivec2 startCell = gridCoordFromPosition(projMotion.position);

		// Copy base grid and mark start and goal as walkable.
		vector<vector<bool>> projWalkable = baseWalkable;
		projWalkable[startCell.y][startCell.x] = true;
		projWalkable[goalCell.y][goalCell.x] = true;

		vector<ivec2> path;
		// For projectile, heuristic is the sum of distance to player and to boss.
		auto projHeuristic = [goalCell, bossCell](const ivec2& pos) -> uint {
			return manhattanDistance(pos, goalCell) + manhattanDistance(pos, bossCell);
		};

		bool foundPath
			= aStarSearch(projWalkable, startCell, goalCell, cols, rows, path, projHeuristic);

		if (foundPath && path.size() > 1) {
			ivec2 nextCell = path[1];
			vec2 targetPos = gridCellCenter(vec2(nextCell.x, nextCell.y));
			vec2 adjustment(0.0f, 0.0f);

			// If the next cell is near a cell then add some off set to avoid clipping issues
			// push the target in the opposite direction of the wall
			if (nextCell.x > 0 && !baseWalkable[nextCell.y][nextCell.x - 1])
				adjustment.x += wallOffset;
			if (nextCell.x < cols - 1 && !baseWalkable[nextCell.y][nextCell.x + 1])
				adjustment.x -= wallOffset;
			if (nextCell.y > 0 && !baseWalkable[nextCell.y - 1][nextCell.x])
				adjustment.y += wallOffset;
			if (nextCell.y < rows - 1 && !baseWalkable[nextCell.y + 1][nextCell.x])
				adjustment.y -= wallOffset;

			targetPos += adjustment;
			vec2 direction = targetPos - projMotion.position;
			float dist = glm::length(direction);
			if (dist > 0.1f) {
				projMotion.velocity = glm::normalize(direction) * 150.0f; // projectile speed
			} else {
				projMotion.velocity = vec2(0, 0);
			}
		} else {
			projMotion.velocity = vec2(0, 0);
		}
	}
}
