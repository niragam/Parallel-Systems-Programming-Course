#include "binary_tree.h"
#include <stdio.h>
#include <stdlib.h>

TreeNode *createNode(int data) {
    TreeNode *newNode = (TreeNode *)malloc(sizeof(TreeNode));
    if (newNode) {
        newNode->data  = data;
        newNode->left  = NULL;
        newNode->right = NULL;
        omp_init_lock(&newNode->lock);
    }
    return newNode;
}

/*
 * findMin_locked: hand-over-hand traversal to the leftmost node.
 * PRECONDITION:  root's lock is HELD by caller.
 * POSTCONDITION: returns the minimum node with its lock HELD.
 */
static TreeNode *findMin_locked(TreeNode *root) {
    TreeNode *current = root;
    while (current->left != NULL) {
        omp_set_lock(&current->left->lock);
        omp_unset_lock(&current->lock);
        current = current->left;
    }
    /* Returns with current->lock held */
    return current;
}

/*
 * insertNode_locked: called with root's lock already held.
 * Hand-over-hand: lock child, unlock parent, recurse.
 */
static void insertNode_locked(TreeNode *root, int data) {
    if (data < root->data) {
        if (root->left == NULL) {
            root->left = createNode(data);
            omp_unset_lock(&root->lock);
        } else {
            omp_set_lock(&root->left->lock);
            omp_unset_lock(&root->lock);
            insertNode_locked(root->left, data);
        }
    } else if (data > root->data) {
        if (root->right == NULL) {
            root->right = createNode(data);
            omp_unset_lock(&root->lock);
        } else {
            omp_set_lock(&root->right->lock);
            omp_unset_lock(&root->lock);
            insertNode_locked(root->right, data);
        }
    } else {
        /* Duplicate — ignore */
        omp_unset_lock(&root->lock);
    }
}

TreeNode *insertNode(TreeNode *root, int data) {
    if (root == NULL)
        return createNode(data);
    omp_set_lock(&root->lock);
    insertNode_locked(root, data);
    return root;
}

/*
 * deleteNode_locked: called with root's lock already held.
 * Returns the (possibly new) subtree root.
 */
static TreeNode *deleteNode_locked(TreeNode *root, int data) {
    if (data < root->data) {
        if (root->left != NULL) {
            omp_set_lock(&root->left->lock);
            omp_unset_lock(&root->lock);
            root->left = deleteNode_locked(root->left, data);
        } else {
            omp_unset_lock(&root->lock);
        }
        return root;
    } else if (data > root->data) {
        if (root->right != NULL) {
            omp_set_lock(&root->right->lock);
            omp_unset_lock(&root->lock);
            root->right = deleteNode_locked(root->right, data);
        } else {
            omp_unset_lock(&root->lock);
        }
        return root;
    } else {
        /* Found the node to delete (root->lock is held) */

        /* Case 1: 0 or 1 child */
        if (root->left == NULL || root->right == NULL) {
            TreeNode *child = (root->left) ? root->left : root->right;
            omp_unset_lock(&root->lock);
            omp_destroy_lock(&root->lock);
            free(root);
            return child;
        }

        /* Case 2: 2 children — replace with in-order successor */
        /* Lock right subtree, find minimum (returns with min locked) */
        omp_set_lock(&root->right->lock);
        TreeNode *minNode = findMin_locked(root->right);

        /* Safe to read: we hold minNode's lock */
        int successorData = minNode->data;
        omp_unset_lock(&minNode->lock);

        root->data = successorData;

        /* Now delete the successor from the right subtree */
        omp_set_lock(&root->right->lock);
        omp_unset_lock(&root->lock);
        root->right = deleteNode_locked(root->right, successorData);
        return root;
    }
}

TreeNode *deleteNode(TreeNode *root, int data) {
    if (root == NULL)
        return NULL;
    omp_set_lock(&root->lock);
    return deleteNode_locked(root, data);
}

bool searchNode(TreeNode *root, int data) {
    if (root == NULL)
        return false;

    TreeNode *current = root;
    omp_set_lock(&current->lock);

    while (current != NULL) {
        if (current->data == data) {
            omp_unset_lock(&current->lock);
            return true;
        } else if (data < current->data) {
            TreeNode *next = current->left;
            if (next != NULL)
                omp_set_lock(&next->lock);
            omp_unset_lock(&current->lock);
            current = next;
        } else {
            TreeNode *next = current->right;
            if (next != NULL)
                omp_set_lock(&next->lock);
            omp_unset_lock(&current->lock);
            current = next;
        }
    }

    return false;
}

TreeNode *findMin(TreeNode *root) {
    if (root == NULL)
        return NULL;
    omp_set_lock(&root->lock);
    TreeNode *result = findMin_locked(root);
    omp_unset_lock(&result->lock);
    return result;
}

/*
 * NOTE: Traversals are not safe under concurrent insert/delete.
 * They are intended to be called when no structural modifications are in progress.
 */
void inorderTraversal(TreeNode *root) {
    if (root == NULL) return;
    inorderTraversal(root->left);
    printf("%d ", root->data);
    inorderTraversal(root->right);
}

void preorderTraversal(TreeNode *root) {
    if (root == NULL) return;
    printf("%d ", root->data);
    preorderTraversal(root->left);
    preorderTraversal(root->right);
}

void postorderTraversal(TreeNode *root) {
    if (root == NULL) return;
    postorderTraversal(root->left);
    postorderTraversal(root->right);
    printf("%d ", root->data);
}

void freeTree(TreeNode *root) {
    if (root == NULL) return;
    freeTree(root->left);
    freeTree(root->right);
    omp_destroy_lock(&root->lock);
    free(root);
}
