#pragma once
#pragma once
#include"RB_Tree_Node.h"
template<class T>
class RB_Tree
{
public:

    RB_Tree_Node<T>* root;

    RB_Tree_Node<T>* nil;

    RB_Tree();

    ~RB_Tree();

    void Left_Rotate(RB_Tree_Node<T>* x);

    void Right_Rotate(RB_Tree_Node<T>* y);

    void Insert(const T& value);

    void Insert_Fixup(RB_Tree_Node<T>* z);

    bool Delete(const T& value);

    void Delete_Fixup(RB_Tree_Node<T>* x);

    void Destroy(RB_Tree_Node<T>* node);

    RB_Tree_Node<T>* Successor(RB_Tree_Node<T>* x);

    void Print(RB_Tree_Node<T>* node, int depth);
};