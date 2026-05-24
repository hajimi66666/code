#pragma once

template<class T>
class RB_Tree_Node
{
public:

    enum Color
    {
        RED,
        BLACK
    };
    T data;
    Color color;
    RB_Tree_Node<T>* left;
    RB_Tree_Node<T>* right;
    RB_Tree_Node<T>* parent;

    // nil 用
    RB_Tree_Node()
    {
        color = BLACK;

        left = nullptr;
        right = nullptr;
        parent = nullptr;
    }
    RB_Tree_Node(const T& value)
    {
        data = value;

        color = RED;

        left = nullptr;
        right = nullptr;
        parent = nullptr;
    }
};