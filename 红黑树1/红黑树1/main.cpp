#include<iostream>
#include"RB_Tree.h"
#include"RB_Tree.cpp"



int main() {
	RB_Tree<int> tree;
	for (int i = 1;i < 10;i++) {
		tree.Insert(i);
	}
	tree.Print(tree.root,0);

	for (int i = 1;i < 10;i++) {
		std::cout << tree.Delete(i) << " ";
	}
	return 0;
}