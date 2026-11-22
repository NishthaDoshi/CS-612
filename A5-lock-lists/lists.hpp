#pragma once
#include <climits>
#include <mutex>

struct Node {
    int key;
    Node* next;
    std::mutex m;               // only used by hand-over-hand
    Node(int k, Node* n) : key(k), next(n) {}
};

struct ListBase {
    virtual bool insert(int k) = 0;
    virtual bool remove(int k) = 0;
    virtual bool find(int k) = 0;
    virtual ~ListBase() {}
};

// ---------- 1. Global lock ----------
class GlobalLockList : public ListBase {
    Node* head;
    std::mutex lock_;
public:
    GlobalLockList() { head = new Node(INT_MIN, new Node(INT_MAX, nullptr)); }
    ~GlobalLockList() {
        while (head) { Node* n = head->next; delete head; head = n; }
    }
    bool insert(int k) override {
        std::lock_guard<std::mutex> g(lock_);
        Node* pred = head; Node* curr = pred->next;
        while (curr->key < k) { pred = curr; curr = curr->next; }
        if (curr->key == k) return false;
        pred->next = new Node(k, curr);
        return true;
    }
    bool remove(int k) override {
        std::lock_guard<std::mutex> g(lock_);
        Node* pred = head; Node* curr = pred->next;
        while (curr->key < k) { pred = curr; curr = curr->next; }
        if (curr->key != k) return false;
        pred->next = curr->next;
        delete curr;
        return true;
    }
    bool find(int k) override {
        std::lock_guard<std::mutex> g(lock_);
        Node* curr = head->next;
        while (curr->key < k) curr = curr->next;
        return curr->key == k;
    }
};

// ---------- 2. Hand-over-hand (lock coupling) ----------
class HandOverHandList : public ListBase {
    Node* head;
public:
    HandOverHandList() { head = new Node(INT_MIN, new Node(INT_MAX, nullptr)); }
    ~HandOverHandList() {
        while (head) { Node* n = head->next; delete head; head = n; }
    }
    bool insert(int k) override {
        head->m.lock();
        Node* pred = head; Node* curr = pred->next;
        curr->m.lock();
        while (curr->key < k) {
            pred->m.unlock();               // release the one behind
            pred = curr; curr = curr->next;
            curr->m.lock();                 // grab the one ahead
        }
        bool ok = (curr->key != k);
        if (ok) pred->next = new Node(k, curr);
        curr->m.unlock(); pred->m.unlock();
        return ok;
    }
    bool remove(int k) override {
        head->m.lock();
        Node* pred = head; Node* curr = pred->next;
        curr->m.lock();
        while (curr->key < k) {
            pred->m.unlock();
            pred = curr; curr = curr->next;
            curr->m.lock();
        }
        bool ok = (curr->key == k);
        if (ok) pred->next = curr->next;
        curr->m.unlock(); pred->m.unlock();
        if (ok) delete curr;   // safe: nobody can reach curr without pred's lock
        return ok;
    }
    bool find(int k) override {
        head->m.lock();
        Node* pred = head; Node* curr = pred->next;
        curr->m.lock();
        while (curr->key < k) {
            pred->m.unlock();
            pred = curr; curr = curr->next;
            curr->m.lock();
        }
        bool ok = (curr->key == k);
        curr->m.unlock(); pred->m.unlock();
        return ok;
    }
};