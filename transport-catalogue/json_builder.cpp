#include "json_builder.h"

namespace json {
    Builder::KeyContext Builder::Key(std::string key) {
        if (is_ready_ || nodes_stack_.empty() || !nodes_stack_.back()->IsMap() || current_key_) {
            throw std::logic_error("Method Key called in incorrect context");
        }

        current_key_ = std::move(key);

        return BaseContext{*this};
    }

    Builder::BaseContext Builder::Value(Node::Value value) {
        if (is_ready_) {
            throw std::logic_error("Builder is already built");
        }

        if (nodes_stack_.empty()) {
            root_ = value;
            is_ready_ = true;
        } else if (nodes_stack_.back()->IsArray()) {
            auto& parent_array = const_cast<Array&>(nodes_stack_.back()->AsArray());
            std::visit(
                [&parent_array](auto&& arg) {
                    parent_array.emplace_back(std::forward<decltype(arg)>(arg));
                }, value);
        } else if (nodes_stack_.back()->IsMap() && current_key_ != std::nullopt) {
            auto& parent_map = const_cast<Dict&>(nodes_stack_.back()->AsMap());
            parent_map[*current_key_] = value;
            current_key_.reset();
        } else {
            throw std::logic_error("Invalid context for Value");
        }

        return BaseContext{*this};
    }

    Builder::DictContext Builder::StartDict() {
        if (is_ready_) {
            throw std::logic_error("Builder is already built");
        }
        if (nodes_stack_.empty()) {
            root_ = Dict{};
            nodes_stack_.push_back(&root_);
        } else if (nodes_stack_.back()->IsArray()) {
            auto& parent_array = const_cast<Array&>(nodes_stack_.back()->AsArray());
            parent_array.push_back(Dict{});
            nodes_stack_.push_back(&parent_array.back());
        } else if (nodes_stack_.back()->IsMap() && current_key_ != std::nullopt) {
            auto& parent_map = const_cast<Dict&>(nodes_stack_.back()->AsMap());
            auto [it, _] = parent_map.emplace(*current_key_, Dict{});
            nodes_stack_.push_back(&it->second);
            current_key_.reset();
        } else {
            throw std::logic_error("Invalid context for StartDict");
        }

        return BaseContext{*this};
    }

    Builder::ArrayContext Builder::StartArray() {
        if (is_ready_) {
            throw std::logic_error("Builder is already built");
        }

        if (nodes_stack_.empty()) {
            root_ = Array{};
            nodes_stack_.push_back(&root_);
        } else if (nodes_stack_.back()->IsArray()) {
            auto& parent_array = const_cast<Array&>(nodes_stack_.back()->AsArray());
            parent_array.push_back(Array{});
            nodes_stack_.push_back(&parent_array.back());
        } else if (nodes_stack_.back()->IsMap() && current_key_ != std::nullopt) {
            auto& parent_map = const_cast<Dict&>(nodes_stack_.back()->AsMap());
            auto [it, _] = parent_map.emplace(*current_key_, Array{});
            nodes_stack_.push_back(&it->second);
            current_key_.reset();
        } else {
            throw std::logic_error("Invalid context for StartArray");
        }

        return BaseContext{*this};
    }

    Builder& Builder::EndDict() {
        if (nodes_stack_.empty() || !nodes_stack_.back()->IsMap() || current_key_) {
            throw std::logic_error("Invalid context for EndDict");
        } else {
            nodes_stack_.pop_back();
        }

        return *this;
    }

    Builder& Builder::EndArray() {
        if (nodes_stack_.empty() || !nodes_stack_.back()->IsArray()) {
            throw std::logic_error("Invalid context for EndArray");
        } else {
            nodes_stack_.pop_back();
        }

        return *this;
    }

    Node Builder::Build() {
        if (root_.IsNull() || !nodes_stack_.empty()) {
            throw std::logic_error("Cannot build an incomplete or empty JSON object");
        }
        return root_;
    }

} // namespace json
