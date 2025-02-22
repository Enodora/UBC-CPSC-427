#include "enemy_pathing_system.hpp"
#include "common.hpp"
#include "world_init.hpp" // for gridCellCenter()
#include <algorithm>
#include <cmath>
#include <iostream>
#include <queue>
#include <vector>

using glm::ivec2;
using std::queue;
using std::vector;

const float PATH_CELL_SIZE = 15.0f;

const float inflationMultiplierX = 0.00009f; // [0,1]
const float inflationMultiplierY = 0.00009f; // [0,1]

// Helper: Given a world position (in pixels), compute its grid cell coordinate.
ivec2 gridCoordFromPosition(const vec2 &pos)
{
  int cellX = static_cast<int>(std::floor(pos.x / PATH_CELL_SIZE));
  int cellY = static_cast<int>(std::floor(pos.y / PATH_CELL_SIZE));
  return ivec2(cellX, cellY);
}

vec2 gridCellCenter2(const vec2 &gridPos)
{
  float centerX = gridPos.x * PATH_CELL_SIZE + PATH_CELL_SIZE / 2.0f;
  float centerY = gridPos.y * PATH_CELL_SIZE + PATH_CELL_SIZE / 2.0f;
  return vec2(centerX, centerY);
}

/**
 * @brief Perform a breadth-first search (BFS) to find a path from start to goal
 * in a 2D grid.
 * @param walkable A 2D grid of booleans indicating whether a cell is walkable.
 * @param start The starting cell.
 * @param goal The goal cell.
 * @param cols The number of columns in the grid.
 * @param rows The number of rows in the grid.
 * @param path The output path from start to goal.
 * @return True if a path was found, false otherwise.
 */
bool bfs(const vector<vector<bool>> &walkable, const ivec2 &start,
         const ivec2 &goal, int cols, int rows, vector<ivec2> &path)
{
  // Create visited and "previous node" matrices.
  vector<vector<bool>> visited(rows, vector<bool>(cols, false));
  vector<vector<ivec2>> prev(rows, vector<ivec2>(cols, ivec2(-1, -1)));
  queue<ivec2> q;

  // Inside the bounds
  if (start.x < 0 || start.x >= cols || start.y < 0 || start.y >= rows)
    return false;
  if (goal.x < 0 || goal.x >= cols || goal.y < 0 || goal.y >= rows)
    return false;

  // Begin BFS.
  q.push(start);
  visited[start.y][start.x] = true;
  bool found = false;

  while (!q.empty())
  {
    ivec2 cur = q.front();
    q.pop();

    if (cur == goal)
    {
      found = true;
      break;
    }

    // 8 neighbors: right, left, down, up and diagonals
    vector<ivec2> neighbors = {
        ivec2(cur.x - 1, cur.y),     // left
        ivec2(cur.x + 1, cur.y),     // right
        ivec2(cur.x, cur.y - 1),     // up
        ivec2(cur.x, cur.y + 1),     // down
        ivec2(cur.x - 1, cur.y - 1), // up-left
        ivec2(cur.x + 1, cur.y - 1), // up-right
        ivec2(cur.x - 1, cur.y + 1), // down-left
        ivec2(cur.x + 1, cur.y + 1)  // down-right
    };

    for (auto nb : neighbors)
    {
      if (nb.x >= 0 && nb.x < cols && nb.y >= 0 && nb.y < rows)
      {
        if (!visited[nb.y][nb.x] && walkable[nb.y][nb.x])
        {
          visited[nb.y][nb.x] = true;
          prev[nb.y][nb.x] = cur;
          q.push(nb);
        }
      }
    }
  }

  if (!found)
    return false;

  // Reconstruct path by walking backwards from the goal.
  vector<ivec2> revPath;
  ivec2 cur = goal;
  while (!(cur.x == -1 && cur.y == -1))
  {
    revPath.push_back(cur);
    cur = prev[cur.y][cur.x];
  }
  std::reverse(revPath.begin(), revPath.end());
  path = revPath;
  return true;
}

// For each enemy, compute a BFS path to the player and update its velocity to
// move toward the next cell.
void EnemyPathFindingSystem::step()
{
  // Make sure there is at least one player.
  if (registry.players.entities.empty())
  {
    return;
  }

  // Assume a single player
  Entity playerEntity = registry.players.entities[0];

  Motion &playerMotion = registry.motions.get(playerEntity);
  // the goal is the player
  ivec2 goalCell = gridCoordFromPosition(playerMotion.position);

  std::cout << "Player position: " << goalCell[0] << ", " << goalCell[1] << std::endl;

  // Determine grid dimensions.
  int cols = WINDOW_WIDTH_PX / PATH_CELL_SIZE;
  int rows = WINDOW_HEIGHT_PX / PATH_CELL_SIZE;

  // Build a 2D grid of "walkable" cells.
  // Initially, assume every cell is walkable.
  vector<vector<bool>> walkable(rows, vector<bool>(cols, true));

  // TODO: We should probably cache this in a global var so that we do not need
  // to recalculate it every frame.
  // recreates the stage in a grid of 1 and 0
  // true is walkable and false is not
  // Mark environment obstacles
  for (Entity env : registry.environments.entities)
  {
    Motion &envMotion = registry.motions.get(env);
    // Compute the half extents from the environment's scale.
    float halfW = envMotion.scale.x / 2.0f;
    float halfH = envMotion.scale.y / 2.0f;
    // Determine the min and max world coordinates of the environment block.
    float minX = envMotion.position.x - halfW;
    float maxX = envMotion.position.x + halfW;
    float minY = envMotion.position.y - halfH;
    float maxY = envMotion.position.y + halfH;
    // Convert these to grid cell coordinates.
    ivec2 cellMin = gridCoordFromPosition(vec2(minX, minY));
    ivec2 cellMax = gridCoordFromPosition(vec2(maxX, maxY));
    int inflationCellsX = static_cast<int>(std::ceil((halfW * inflationMultiplierX) / PATH_CELL_SIZE));
    int inflationCellsY = static_cast<int>(std::ceil((halfH * inflationMultiplierY) / PATH_CELL_SIZE));
    // Mark every cell covered by this AABB as unwalkable.
    for (int y = cellMin.y - inflationCellsY; y <= cellMax.y + inflationCellsY; y++)
    {
        for (int x = cellMin.x - inflationCellsX; x <= cellMax.x + inflationCellsX; x++)
        {
            if (x >= 0 && x < cols && y >= 0 && y < rows)
            {
                walkable[y][x] = false;
            }
        }
    }
  }

  // leftmost and rightmost are not walkable
  for (int y = 0; y < rows; y++)
  {
    walkable[y][0] = false;
    walkable[y][cols - 1] = false;
  }

  // print walkable
  std::cout << "=============" << std::endl;
  for (int y = 0; y < rows; y++)
  {
    for (int x = 0; x < cols; x++)
    {
      std::cout << walkable[y][x] << " ";
    }
    std::cout << std::endl;
  }
  std::cout << "=============" << std::endl;

  walkable[goalCell[1]][goalCell[0]] = true;

  // For each enemy, compute a path to the player and update its velocity.
  for (Entity enemy : registry.enemies.entities)
  {
    Enemy &enemyData = registry.enemies.get(enemy);
    if (!enemyData.has_tracking)
    {
      continue;
    }

    Motion &enemyMotion = registry.motions.get(enemy);
    // starts from the enemy's current position
    ivec2 startCell = gridCoordFromPosition(enemyMotion.position);
    walkable[startCell[1]][startCell[0]] = true;

    vector<ivec2> path;
    bool foundPath = bfs(walkable, startCell, goalCell, cols, rows, path);

    // If path found and there is a path
    if (foundPath && path.size() > 1)
    {
      ivec2 nextCell = path[1];

      // get the center of the grid cell
      vec2 targetPos = gridCellCenter2(vec2(nextCell.x, nextCell.y));
      // Calc the direction vector from the enemy’s current position to target
      vec2 direction = targetPos - enemyMotion.position;
      float dist = glm::length(direction);
      if (dist > 0.1f)
      {
        // Normalize the direction vector
        direction = glm::normalize(direction);
        // Set enemy speed (you can tweak this value).
        float enemySpeed = 100.0f; // units per second
        enemyMotion.velocity = direction * enemySpeed;
      }
      else
      {
        enemyMotion.velocity = vec2(0, 0);
      }
    }
    else
    {
      // If no path was found (or already at the goal cell), stop the enemy.
      enemyMotion.velocity = vec2(0, 0);
    }
  }
}