// In Node.h
#ifndef node_h
#define node_h
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <functional> 

class Node{
public:
    bool walkable;
    int gridX;
    int gridY;
    int gCost;
    int hCost;
    Node* parent;
    
    Node(){
        parent = nullptr;
    }
    
    Node(bool _walkable, int _gridX, int _gridY){
        walkable = _walkable;
        gridX = _gridX;
        gridY = _gridY;
        parent = nullptr;
    }
    
    int fCost(){
        return gCost + hCost;
    }
    
    bool operator==(const Node& other) const {
        return gridX == other.gridX && gridY == other.gridY;
    }
};

namespace std {
    template<>
    struct hash<Node> {
        size_t operator()(const Node& node) const {
            // Combine hashes of gridX and gridY
            return hash<int>()(node.gridX) ^ (hash<int>()(node.gridY) << 1);
        }
    };
}
#endif