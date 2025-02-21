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

int inflationCellsX = (int)ceil((INVADER_BB_WIDTH / 2.0f) / ENV_BLOCK_WIDTH_PX);
int inflationCellsY = (int)ceil((INVADER_BB_HEIGHT / 2.0f) / ENV_BLOCK_HEIGHT_PX);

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


  // Determine grid dimensions.
  int cols = WINDOW_WIDTH_PX / ENV_BLOCK_WIDTH_PX;
  int rows = WINDOW_HEIGHT_PX / ENV_BLOCK_HEIGHT_PX;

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
    ivec2 cell = gridCoordFromPosition(envMotion.position);
    if (cell.y < rows - 1) 
    {
        // Mark the obstacle cell and its 8 neighbors as unwalkable.
        // stop clipping
        for (int dy = -inflationCellsY; dy <= inflationCellsY; ++dy)
        {
            for (int dx = -inflationCellsX; dx <= inflationCellsX; ++dx)
            {
                int nx = cell.x + dx;
                int ny = cell.y + dy;
                if (nx >= 0 && nx < cols && ny >= 0 && ny < rows)
                {
                    walkable[ny][nx] = false;
                }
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
  // std::cout << "==============" << std::endl;
  // for (int i = 0; i < rows; i++)
  // {
  //   for (int j = 0; j < cols; j++)
  //   {
  //     std::cout << walkable[i][j];
  //   }
  //   std::cout << std::endl;
  // }
  // std::cout << "==============" << std::endl;

  if (goalCell.x >= 0 && goalCell.x < cols && goalCell.y >= 0 && goalCell.y < rows) {
    walkable[goalCell.y][goalCell.x] = true;
  }

  // For each enemy, compute a path to the player and update its velocity.
  for (Entity enemy : registry.enemies.entities)
  {
    Enemy &enemyData = registry.enemies.get(enemy);
    if (!enemyData.has_tracking)
    {
      continue;
    }

    Motion &enemyMotion = registry.motions.get(enemy);
    vec2 enemyCenter = enemyMotion.position;
    // starts from the enemy's current position
    ivec2 startCell = gridCoordFromPosition(enemyCenter);

    vector<ivec2> path;

    bool foundPath = bfs(walkable, startCell, goalCell, cols, rows, path);


    // std::cout << "Found path: " << foundPath << std::endl;
    // std::cout<< "Next path " << path[1][0] << path[1][1] << std::endl;
    // std::cout << "Start cell: " << startCell[0] << startCell[1] << std::endl;
    // std::cout <<"Prev next path: " << prev_next_path[0] << prev_next_path[1] << std::endl;

    std::cout << "Found Path: " << foundPath << std::endl;

    // If path found and there is a path
    if (foundPath && path.size() > 1)
    {
      ivec2 nextCell = path[1];

      // get the center of the grid cell
      vec2 targetPos = gridCellCenter(vec2(nextCell.x, nextCell.y));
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
