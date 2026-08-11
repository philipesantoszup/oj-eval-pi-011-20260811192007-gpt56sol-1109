#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * A mergeable max-priority queue implemented as a leftist heap.
 *
 * Comparisons in meld are all performed on the way down, while pointer
 * changes are performed only on the way back up.  Consequently, if a
 * comparison throws, neither input tree has been changed.
 */
template<typename T, class Compare = std::less<T> >
class priority_queue {
private:
	struct node {
		T value;
		node *left, *right;
		size_t dist;

		explicit node(const T &v)
			: value(v), left(NULL), right(NULL), dist(1) {}
	};

	node *root;
	size_t count;
	Compare comp;

	static size_t rank(node *p) { return p == NULL ? 0 : p->dist; }

	bool less_than(const T &a, const T &b) {
		try {
			return comp(a, b);
		} catch (...) {
			throw runtime_error();
		}
	}

	/* No links are changed until the recursive call has succeeded. */
	node *meld(node *a, node *b) {
		if (a == NULL) return b;
		if (b == NULL) return a;
		if (less_than(a->value, b->value)) {
			node *tmp = a;
			a = b;
			b = tmp;
		}
		node *new_right = meld(a->right, b);
		a->right = new_right;
		if (rank(a->left) < rank(a->right)) {
			node *tmp = a->left;
			a->left = a->right;
			a->right = tmp;
		}
		a->dist = rank(a->right) + 1;
		return a;
	}

	/* Iterative destruction avoids overflowing the stack on a long left arm. */
	static void clear(node *p) {
		while (p != NULL) {
			if (p->left == NULL) {
				node *next = p->right;
				delete p;
				p = next;
			} else {
				node *next = p->left;
				p->left = next->right;
				next->right = p;
				p = next;
			}
		}
	}

	static node *clone(const node *p) {
		if (p == NULL) return NULL;
		node *q = new node(p->value);
		q->dist = p->dist;
		try {
			q->left = clone(p->left);
			q->right = clone(p->right);
		} catch (...) {
			clear(q);
			throw;
		}
		return q;
	}

public:
	priority_queue() : root(NULL), count(0), comp() {}

	priority_queue(const priority_queue &other)
		: root(NULL), count(other.count), comp(other.comp) {
		root = clone(other.root);
	}

	~priority_queue() { clear(root); }

	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		priority_queue tmp(other);
		node *old_root = root;
		root = tmp.root;
		tmp.root = old_root;
		size_t old_count = count;
		count = tmp.count;
		tmp.count = old_count;
		return *this;
	}

	const T &top() const {
		if (root == NULL) throw container_is_empty();
		return root->value;
	}

	void push(const T &e) {
		node *fresh = new node(e);
		try {
			node *result = meld(root, fresh);
			root = result;
			++count;
		} catch (...) {
			delete fresh;
			throw;
		}
	}

	void pop() {
		if (root == NULL) throw container_is_empty();
		node *old = root;
		node *result = meld(old->left, old->right);
		root = result;
		--count;
		delete old;
	}

	size_t size() const { return count; }

	bool empty() const { return count == 0; }

	void merge(priority_queue &other) {
		if (this == &other || other.root == NULL) return;
		node *result = meld(root, other.root);
		root = result;
		count += other.count;
		other.root = NULL;
		other.count = 0;
	}
};

}

#endif
