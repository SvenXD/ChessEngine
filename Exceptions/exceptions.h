#pragma once
#include <stdexcept>
#include <string>

class ChessException : public std::runtime_error {
public:
    ChessException(const std::string& msg) : std::runtime_error(msg) {}
};

class ChessFileException : public ChessException {
public:
    ChessFileException(const std::string& msg) : ChessException(msg) {}
};

class ChessAPIException : public ChessException {
public:
    ChessAPIException(const std::string& msg) : ChessException(msg) {}
};
