#pragma once
#include <iostream>
#include <cstdint>

const size_t BYTE_SIZE = 8;

class AdvancedInputStream {
public:
    int position;

    explicit AdvancedInputStream(std::istream& input);

    void ResetByte();

    uint8_t ReadBit();

    uint16_t ReadNumber(size_t bits_count);

    bool ReadChar(char& c);

    void MoveToTheStart();

private:
    std::istream& input_;
    uint8_t
        current_byte_;  // временный байт откуда постоянно считываем биты, при 8 битах он вводится с потока и меняется
    uint8_t current_byte_bit_;  // бит который необходимо считать на данный момент
};

class AdvancedOutputStream {
public:
    explicit AdvancedOutputStream(std::ostream& output);

    void ResetByte();

    void WriteBit(uint8_t value);

    void WriteNumberLE(int a, size_t bits_count);

    void WriteNumberBE(int a, size_t bits_count);

    void WriteChar(const char& c);

    void CloseStream();

private:
    std::ostream& output_;
    uint8_t
        current_byte_;  // временный байт куда постоянно записываем биты, при 8 битах он выводится в поток и обнуляется
    uint8_t current_byte_bit_;  // бит, который необходимо вывести на данный момент
};