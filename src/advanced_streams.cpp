#include "advanced_streams.h"
#include <iostream>
#include <fstream>

const uint16_t BYTE_BIT_BEGIN = 7;
const uint16_t BYTE_BIT_END = 0;
const uint16_t EMPTY_BYTE = 0;

// Input

void AdvancedInputStream::ResetByte() {
    current_byte_ = EMPTY_BYTE;
    current_byte_bit_ = BYTE_BIT_BEGIN;
}

AdvancedInputStream::AdvancedInputStream(std::istream& input) : input_(input) {
    position = 0;
    ResetByte();
}

uint8_t AdvancedInputStream::ReadBit() {
    position++;

    if (current_byte_bit_ == BYTE_BIT_BEGIN) {
        ResetByte();
        input_.read(reinterpret_cast<char*>(&current_byte_), sizeof(current_byte_));
        if (!input_.good()) {  // error catch
            throw std::runtime_error("Couldn't read the file properly! Make sure that the file is valid.");
        }
    }

    uint8_t final_bit = (current_byte_ >> current_byte_bit_) & 1;

    if (current_byte_bit_ == BYTE_BIT_END) {  // переходим к следующему считываемому биту
        current_byte_bit_ = BYTE_BIT_BEGIN;
    } else {
        --current_byte_bit_;
    }

    return final_bit;
}

uint16_t AdvancedInputStream::ReadNumber(size_t bits_count) {
    u_int16_t number = 0;
    for (size_t bit_ind = 0; bit_ind < bits_count; bit_ind++) {

        uint16_t another_bit = static_cast<uint16_t>(ReadBit());
        number |= (another_bit << bit_ind);
    }
    return number;
}

bool AdvancedInputStream::ReadChar(char& c) {
    input_.read(&c, sizeof(c));
    return (input_.good());
}

void AdvancedInputStream::MoveToTheStart() {
    input_.clear();
    input_.seekg(0);
}

// Output

void AdvancedOutputStream::ResetByte() {
    current_byte_ = EMPTY_BYTE;
    current_byte_bit_ = BYTE_BIT_BEGIN;
}

AdvancedOutputStream::AdvancedOutputStream(std::ostream& output) : output_(output) {
    ResetByte();
}

void AdvancedOutputStream::WriteBit(uint8_t value) {  // технически ложит бит с данным значением в поток
    current_byte_ |= (value << current_byte_bit_);  // записали во временный байт исходный бит

    if (current_byte_bit_ == 0) {
        output_.write(reinterpret_cast<char*>(&current_byte_), sizeof(current_byte_));
        ResetByte();
        return;
    }
    --current_byte_bit_;
}

void AdvancedOutputStream::WriteNumberLE(int a, size_t bits_count) {  // запись числа в файл в формате Little-Endian
    for (size_t bit_ind = 0; bit_ind < bits_count; ++bit_ind) {
        if ((a >> bit_ind) & 1) {
            WriteBit(1);
        } else {
            WriteBit(0);
        }
    }
}

void AdvancedOutputStream::WriteNumberBE(int a, size_t bits_count) {
    for (size_t bit_ind = bits_count - 1; bit_ind >= 0; --bit_ind) {
        if ((a >> bit_ind) & 1) {
            WriteBit(1);
        } else {
            WriteBit(0);
        }
    }
}

void AdvancedOutputStream::WriteChar(const char& c) {
    output_.write(&c, sizeof(c));
}

void AdvancedOutputStream::CloseStream() {
    if (current_byte_bit_ == BYTE_BIT_BEGIN) {
        return;
    }
    output_.write(reinterpret_cast<char*>(&current_byte_),
                  sizeof(current_byte_));  // если что-то осталось во временном байте - записываем в поток
    ResetByte();
}