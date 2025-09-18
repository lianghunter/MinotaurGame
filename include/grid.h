#ifndef grid_h
#define grid_h

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <node.h>
#include <vector>
#include <list>

using std::vector;
using std::list;

class Grid{
public:
    vector<glm::vec3> cubePositions;
    float nodeRadius = 0.5f;
    vector<vector<Node>> grid;

    float nodeDiameter = 2*nodeRadius;
    int gridSizeX =  25;
    int gridSizeY =  25;

    Grid(vector<glm::vec3> _cubePositions){
        cubePositions = _cubePositions;
        CreateGrid(); 
    }

    void CreateGrid(){
        glm::vec3 worldBottomLeft(0.0f, 0.0f, 0.0f);
        grid.resize(gridSizeX);  // Set X dimension
        for (int x = 0; x < gridSizeX; x++) {
            grid[x].resize(gridSizeY);  // Set Y dimension
            for(int y = 0; y < gridSizeY; y++){
                bool walkable = true;
                for(int i = 0; i < cubePositions.size(); i++){
                    if(static_cast<int>(std::round(cubePositions[i].x)) == x && static_cast<int>(std::round(cubePositions[i].z)) == y){
                        walkable = false;
                        break;
                    }
                }
                grid[x][y] = Node(walkable, x, y);
            }
        }
    }

    list<Node> GetNeighbords(Node node){
        list<Node> neighbors;
        for(int x = -1; x <= 1; x++){
            for(int y = -1; y <= 1; y++){
                if(x == 0 && y == 0) continue;
                int checkX = node.gridX + x;
                int checkY = node.gridY + y;
                if(checkX >= 0 && checkX < gridSizeX && checkY >= 0 && checkY < gridSizeY){
                    neighbors.push_back(grid[checkX][checkY]);
                }
            }
        }
        return neighbors;
    }

    list<Node> path;

};

#endif