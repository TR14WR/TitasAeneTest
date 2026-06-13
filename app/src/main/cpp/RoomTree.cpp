#include "RoomTree.h"
#include "NativeConfig.h"

#include <chrono>
#include <random>

RoomTree::RoomTree() {
    root_ = std::make_unique<RoomNode>();
    root_->name = makeName();
    root_->seed = makeSeed();
    current_ = root_.get();
}

const std::string& RoomTree::currentName() const {
    static const std::string kEmpty = "";
    return current_ ? current_->name : kEmpty;
}

uint32_t RoomTree::makeSeed() {
    uint64_t t = uint64_t(std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::random_device rd;
    uint64_t mix = t ^ (uint64_t(rd()) << 32) ^ uint64_t(rd());
    // xorshift*
    mix ^= mix >> 12;
    mix ^= mix << 25;
    mix ^= mix >> 27;
    return uint32_t((mix * 2685821657736338717ULL) & 0xFFFFFFFFu);
}

std::string RoomTree::makeName() {
    // A-1..A-9, then B-1.. etc. Children inherit current letter until it rolls over.
    if (number_ > 9) {
        number_ = 1;
        if (letter_ < 'Z') {
            letter_ = char(letter_ + 1);
        } else {
            letter_ = 'A';
        }
    }
    std::string out;
    out.reserve(4);
    out.push_back(letter_);
    out.push_back('-');
    out += std::to_string(number_);
    number_++;
    return out;
}

RoomNode* RoomTree::ensureLeft(RoomNode* node) {
    if (!node) return nullptr;
    if (!node->left) {
        node->left = std::make_unique<RoomNode>();
        node->left->parent = node;
        node->left->name = makeName();
        node->left->seed = makeSeed();
        discoveredCount_++;
    }
    return node->left.get();
}

RoomNode* RoomTree::ensureRight(RoomNode* node) {
    if (!node) return nullptr;
    if (!node->right) {
        node->right = std::make_unique<RoomNode>();
        node->right->parent = node;
        node->right->name = makeName();
        node->right->seed = makeSeed();
        discoveredCount_++;
    }
    return node->right.get();
}

bool RoomTree::canGoParent() const {
    return current_ && current_->parent;
}

void RoomTree::goParent() {
    if (canGoParent()) current_ = current_->parent;
}

void RoomTree::goLeft() {
    current_ = ensureLeft(current_);
}

void RoomTree::goRight() {
    current_ = ensureRight(current_);
}

int RoomTree::depth(RoomNode* node) {
    int d = 0;
    while (node && node->parent) {
        ++d;
        node = node->parent;
    }
    return d;
}

bool RoomTree::isFinalRoom(RoomNode* node) {
    return depth(node) >= kFinalRoomDepth;
}

