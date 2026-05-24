#include"RB_Tree.h"
#include<iostream>
template<class T>
RB_Tree<T>::RB_Tree()
{
    nil = new RB_Tree_Node<T>();

    nil->color = RB_Tree_Node<T>::BLACK;

    nil->left = nil;
    nil->right = nil;
    nil->parent = nil;

    root = nil;
}
template<class T>
RB_Tree<T>::~RB_Tree()
{
    Destroy(root);

    delete nil;
}
//插入
template<class T>
void RB_Tree<T>::Insert(const T& insert_value) {
    RB_Tree_Node<T>* z = new RB_Tree_Node<T>(insert_value);
    z->left = nil;
    z->right = nil;
    RB_Tree_Node<T>* y = nil;
    RB_Tree_Node<T>* x = root;
    while (x != nil) {
        y = x;
        if (z->data < x->data) {
            x = x->left;
        }
        else {
            x = x->right;
        }
    }
    z->parent = y;
    if (y == nil) {
        root = z;
    }
    else if (z->data < y->data) {
        y->left = z;
    }
    else {
        y->right = z;
    }
    z->color = RB_Tree_Node<T>::RED;
    Insert_Fixup(z);

}
// 删除
template<class T>
bool RB_Tree<T>::Delete(const T& value)
{
    RB_Tree_Node<T>* z = root;
    // 查找节点
    while (z != nil && z->data != value)
    {
        if (value < z->data)
        {
            z = z->left;
        }
        else
        {
            z = z->right;
        }
    }
    // 没找到
    if (z == nil)
    {
        return false;
    }

    RB_Tree_Node<T>* y = z;
    RB_Tree_Node<T>* x = nil;
    typename RB_Tree_Node<T>::Color y_original_color = y->color;
    // 情况1：左孩子为空
    if (z->left == nil)
    {
        x = z->right;
        // root
        if (z == root)
        {
            root = z->right;

            if (root != nil)
            {
                root->parent = nil;
            }
        }
        else
        {
            if (z == z->parent->left)
            {
                z->parent->left = z->right;
            }
            else
            {
                z->parent->right = z->right;
            }
            z->right->parent = z->parent;
        }
    }

    // 情况2：右孩子为空
    else if (z->right == nil)
    {
        x = z->left;

        // root
        if (z == root)
        {
            root = z->left;

            if (root != nil)
            {
                root->parent = nil;
            }
        }
        else
        {
            if (z == z->parent->left)
            {
                z->parent->left = z->left;
            }
            else
            {
                z->parent->right = z->left;
            }

            z->left->parent = z->parent;
        }
    }
    // 情况3：左右孩子都存在
    else
    {
        // 后继
        y = Successor(z);

         y_original_color = y->color;

        x = y->right;

        // successor不是z的直接右孩子
        if (y->parent != z)
        {
            // 把y从原位置摘掉
            y->parent->left = y->right;

            y->right->parent = y->parent;

            // 接管z右子树
            y->right = z->right;

            z->right->parent = y;
        }

        // root情况
        if (z == root)
        {
            root = y;

            y->parent = nil;
        }
        else
        {
            if (z == z->parent->left)
            {
                z->parent->left = y;
            }
            else
            {
                z->parent->right = y;
            }

            y->parent = z->parent;
        }

        // 接管左子树
        y->left = z->left;

        z->left->parent = y;

        // 继承颜色
        y->color = z->color;
    }

    delete z;

    // 删除黑节点需要修复
    if (y_original_color == RB_Tree_Node<T>::BLACK)
    {
        Delete_Fixup(x);
    }

    return true;
}
//插入修复
template<class T>
void RB_Tree<T>::Insert_Fixup(RB_Tree_Node<T>* z)
{
    // 父节点是红色需要修复
    while (z->parent->color == RB_Tree_Node<T>::RED)
    {

        // parent 是 左孩子
        if (z->parent == z->parent->parent->left)
        {
            // uncle
            RB_Tree_Node<T>* y =
                z->parent->parent->right;
            // CASE 1 : uncle 是红色
            if (y->color == RB_Tree_Node<T>::RED)
            {
                z->parent->color =
                    RB_Tree_Node<T>::BLACK;

                y->color =
                    RB_Tree_Node<T>::BLACK;

                z->parent->parent->color =
                    RB_Tree_Node<T>::RED;

                // 继续向上修复
                z = z->parent->parent;
            }

            //  uncle 是黑色

            else
            {

                // CASE 2 : LR
                if (z == z->parent->right)
                {
                    z = z->parent;

                    Left_Rotate(z);
                }

                // CASE 3 : LL
                z->parent->color =
                    RB_Tree_Node<T>::BLACK;

                z->parent->parent->color =
                    RB_Tree_Node<T>::RED;

                Right_Rotate(z->parent->parent);
            }
        }

        // parent 是 grandparent 的右孩子 
        else
        {
            // uncle
            RB_Tree_Node<T>* y =
                z->parent->parent->left;

            // CASE 1 : uncle 是红色
            if (y->color == RB_Tree_Node<T>::RED)
            {
                z->parent->color =
                    RB_Tree_Node<T>::BLACK;

                y->color =
                    RB_Tree_Node<T>::BLACK;

                z->parent->parent->color =
                    RB_Tree_Node<T>::RED;

                z = z->parent->parent;
            }

            // CASE 2 / 3 : uncle 是黑色
            else
            {
                
                // CASE 2 : RL
              
                if (z == z->parent->left)
                {
                    z = z->parent;

                    Right_Rotate(z);
                }

                // CASE 3 : RR
                z->parent->color =
                    RB_Tree_Node<T>::BLACK;

                z->parent->parent->color =
                    RB_Tree_Node<T>::RED;

                Left_Rotate(z->parent->parent);
            }
        }
    }

    // root 必须是黑色
    root->color = RB_Tree_Node<T>::BLACK;
}
//删除修复
template<class T>
void RB_Tree<T>::Delete_Fixup(RB_Tree_Node<T>* x)
{
    while (x != root &&
        x->color == RB_Tree_Node<T>::BLACK)
    {
        // x 是左孩子
        if (x == x->parent->left)
        {
            RB_Tree_Node<T>* w =
                x->parent->right; 

            // CASE 1 : RED
            if (w->color == RB_Tree_Node<T>::RED)
            {
                w->color =
                    RB_Tree_Node<T>::BLACK;

                x->parent->color =
                    RB_Tree_Node<T>::RED;

                Left_Rotate(x->parent);

                w = x->parent->right;
            }

            
            // CASE 2 :  黑，两个孩子黑
            
            if (w->left->color ==
                RB_Tree_Node<T>::BLACK &&
                w->right->color ==
                RB_Tree_Node<T>::BLACK)
            {
                w->color =
                    RB_Tree_Node<T>::RED;

                x = x->parent;
            }

            // CASE 3 / CASE 4
            else
            {

                // CASE 3 :
                //黑
                // 近侄红
                // 远侄黑

                if (w->right->color ==
                    RB_Tree_Node<T>::BLACK)
                {
                    w->left->color =
                        RB_Tree_Node<T>::BLACK;

                    w->color =
                        RB_Tree_Node<T>::RED;

                    Right_Rotate(w);

                    w = x->parent->right;
                }

               
                // CASE 4 :
                //  黑
                // 远侄子红
              
                w->color =
                    x->parent->color;

                x->parent->color =
                    RB_Tree_Node<T>::BLACK;

                w->right->color =
                    RB_Tree_Node<T>::BLACK;

                Left_Rotate(x->parent);

                x = root;
            }
        }

        
        // x 是父亲的右孩子
        
        else
        {
            RB_Tree_Node<T>* w =
                x->parent->left;         
            // CASE 1
          
            if (w->color == RB_Tree_Node<T>::RED)
            {
                w->color =
                    RB_Tree_Node<T>::BLACK;

                x->parent->color =
                    RB_Tree_Node<T>::RED;

                Right_Rotate(x->parent);

                w = x->parent->left;
            }

           
            // CASE 2
     
            if (w->right->color ==
                RB_Tree_Node<T>::BLACK &&
                w->left->color ==
                RB_Tree_Node<T>::BLACK)
            {
                w->color =
                    RB_Tree_Node<T>::RED;

                x = x->parent;
            }

       
            // CASE 3 / 4
           
            else
            {
                
                // CASE 3
               
                if (w->left->color ==
                    RB_Tree_Node<T>::BLACK)
                {
                    w->right->color =
                        RB_Tree_Node<T>::BLACK;

                    w->color =
                        RB_Tree_Node<T>::RED;

                    Left_Rotate(w);

                    w = x->parent->left;
                }

                // CASE 4
                
                w->color =
                    x->parent->color;

                x->parent->color =
                    RB_Tree_Node<T>::BLACK;

                w->left->color =
                    RB_Tree_Node<T>::BLACK;

                Right_Rotate(x->parent);

                x = root;
            }
        }
    }

    x->color = RB_Tree_Node<T>::BLACK;
}
//左旋
template<class T>
void RB_Tree<T>::Left_Rotate(RB_Tree_Node<T>* x) {
    RB_Tree_Node<T>* y = x->right;
    x->right = y->left;
    if (y->left != nil) {
        y->left->parent = x;
    }
    y->parent = x->parent;
    if (x->parent == nil) {
        root = y;
    }
    else if (x == x->parent->left) {
        x->parent->left = y;
    }
    else {
        x->parent->right = y;
    }
    y->left = x;
    x->parent = y;
}
//右旋
template<class T>
void RB_Tree<T>::Right_Rotate(RB_Tree_Node<T>* x) {
    RB_Tree_Node<T>* y = x->left;
    x->left = y->right;
    if (y->right != nil) {
        y->right->parent = x;
    }

    y->parent = x->parent;
    if (x->parent == nil) {
        root = y;
    }
    else if (x == x->parent->left) {
        x->parent->left = y;
    }
    else {
        x->parent->right = y;
    }
    y->right = x;
    x->parent = y;
}
//后继
template<class T>
RB_Tree_Node<T>* RB_Tree<T>::Successor(RB_Tree_Node<T>* x) {
    RB_Tree_Node<T>* y = x->right;
    while (y->left != nil) {
        y = y->left;
    }
    return y;
}

template<class T>
void RB_Tree<T>::Destroy(RB_Tree_Node<T>* node)
{
    if (node == nil)
    {
        return;
    }

    Destroy(node->left);

    Destroy(node->right);

    delete node;
}
//打印
template<class T>
void RB_Tree<T>::Print(RB_Tree_Node<T>* node, int depth)
{
    if (node == nil)
        return;

    Print(node->right, depth + 1);

    for (int i = 0; i < depth; i++) {
        std::cout << "    ";
    }

    std::cout << node->data
        << "("
        << (node->color == RB_Tree_Node<T>::RED ? "R" : "B")
        << ")"
        << std::endl;

    Print(node->left, depth + 1);
}