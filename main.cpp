#include <QApplication>

#include <QFile>
#include <QDebug>
#include <QByteArray>

#include <chrono>

#include "window.h"


uint8_t RAM[4096];
uint16_t stack[16];

unsigned char chip8_fontset[] = {
  0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
  0x20, 0x60, 0x20, 0x20, 0x70, // 1
  0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
  0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
  0x90, 0x90, 0xF0, 0x10, 0x10, // 4
  0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
  0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
  0xF0, 0x10, 0x20, 0x40, 0x40, // 7
  0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
  0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
  0xF0, 0x90, 0xF0, 0x90, 0x90, // A
  0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
  0xF0, 0x80, 0x80, 0x80, 0xF0, // C
  0xE0, 0x90, 0x90, 0x90, 0xE0, // D
  0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
  0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

uint8_t delayTimer;
uint8_t soundTimer;

bool waitPressed = true;
uint8_t indexKey;

void handleOpCode(Window& window);

struct CPU {
    uint8_t V[16];
    uint8_t SP, DT, ST;
    uint16_t IR, PC;
}cpu;

int main(int argc, char *argv[])
{
    
    QApplication app(argc, argv);
    QFile* file = new QFile("pong.ch8");
    if (!file->isOpen()) {
        file->open(QIODevice::ReadOnly);
    }
    auto data = file->readAll();
    //qDebug() << data;
    memcpy(RAM, chip8_fontset, 80);
    memcpy(RAM+0x200, data.constData(), data.size());
    cpu.PC = 0x200;
    Window window(nullptr);
    window.setMinimumSize(640,320);
    window.setMaximumSize(640,320);
    QObject::connect(&window, &Window::keyPressed, [](uint8_t index) {
        if (waitPressed) {
            waitPressed = false;
            indexKey = index;
        }
        });
    window.show();
    handleOpCode(window);
    return app.exec();
}

void handleOpCode(Window& window) {
    while (true) {
        static auto last = std::chrono::high_resolution_clock::now();

        auto now = std::chrono::high_resolution_clock::now();
        auto delta = std::chrono::duration_cast<std::chrono::microseconds>(now - last);
        if (delta.count() >= 16667) {
            last = now;
            if (delayTimer > 0)
                delayTimer--;

            if (soundTimer > 0)
                soundTimer--;
        }
        else {
            continue;
        }
        QCoreApplication::processEvents();
        qDebug() << Qt::hex << RAM[cpu.PC] << RAM[cpu.PC + 1];
        uint8_t high_byte = RAM[cpu.PC];
        uint8_t low_byte = RAM[cpu.PC+1];

        uint8_t first_nibl = high_byte >> 4;
        uint8_t second_nibl = high_byte & 0x0F;
        uint8_t third_nibl = low_byte >> 4;
        uint8_t fourth_nibl = low_byte & 0x0F;
        switch (first_nibl) {
            case 0:
                if (second_nibl == 0 && RAM[cpu.PC+1] == 0xE0) {//0x0E0 - очистка экрана
                    window.clearWindow();
                    cpu.PC += 2;
                }
                else if (second_nibl == 0 && RAM[cpu.PC+1] == 0xEE) { //0x0EE - Возврат из подпрограммы
                    cpu.PC = stack[--cpu.SP];
                    cpu.PC += 2;
                }
                else {//рудимент(прыжок на нативный асм)
                    cpu.PC += 2;
                }
                break;
            case 1://0x1NNN прыжок на NNN
                cpu.PC = ((high_byte & 0x0F) << 8) | low_byte;
                break;
            case 2://0x2NNN вызов подпрограммы по NNN
                stack[cpu.SP++] = cpu.PC;
                cpu.PC = ((high_byte & 0x0F) << 8) | low_byte;
                break;
            case 3://0x3VNN условный прыжок если в регистре под номером V лежит NN
                if (cpu.V[second_nibl] == low_byte) {
                    cpu.PC += 4;
                }
                else cpu.PC += 2;
                break;
            case 4:// 0x4VNN условный прыжок если в регистре под номером V НЕ лежит NN
                if (cpu.V[second_nibl] != low_byte) {
                    cpu.PC += 4;
                }
                else cpu.PC += 2;
                break;
            case 5:// 0x5XY0 условный прыжок, если регистр VY == VX
                if (fourth_nibl != 0) {
                    qDebug()<<"Unknow opcode" << Qt::hex << RAM[cpu.PC] << RAM[cpu.PC + 1];
                    cpu.PC += 2;
                }
                else {
                    if (cpu.V[second_nibl] == cpu.V[third_nibl]) {
                        cpu.PC += 4;
                    }
                    else cpu.PC += 2;
                }
                break;
            case 6:// 0x6XNN установить значение в VX = NN
                cpu.V[second_nibl] = (third_nibl << 4 | fourth_nibl);
                cpu.PC += 2;
                break;
            case 7:// 0x7XNN добавить к регистру VX значение NN
                cpu.V[second_nibl] += (third_nibl << 4 | fourth_nibl);
                cpu.PC += 2;
                break;
            case 8:
                switch (fourth_nibl)
                {
                case 0: //0x8XY0 
                    cpu.V[second_nibl] = cpu.V[third_nibl];
                    cpu.PC += 2;
                    break;
                case 1: //0x8XY1
                    cpu.V[second_nibl] |= cpu.V[third_nibl];
                    cpu.PC += 2;
                    break;
                case 2: //0x8XY2
                    cpu.V[second_nibl] &= cpu.V[third_nibl];
                    cpu.PC += 2;
                    break;
                case 3: //0x8XY3
                    cpu.V[second_nibl] ^= cpu.V[third_nibl];
                    cpu.PC += 2;
                    break;
                case 4://0x8XY4
                    if (cpu.V[second_nibl] > UINT8_MAX - cpu.V[third_nibl]) {
                        cpu.V[second_nibl] += cpu.V[third_nibl];
                        cpu.V[0xF] = 1;
                    }
                    else {
                        cpu.V[second_nibl] += cpu.V[third_nibl];
                        cpu.V[0xF] = 0;
                    }
                    cpu.PC += 2;
                    break;
                case 5:
                    if (cpu.V[second_nibl] < cpu.V[third_nibl]) {
                        cpu.V[second_nibl] -= cpu.V[third_nibl];
                        cpu.V[0xF] = 0;
                    }
                    else {
                        cpu.V[second_nibl] -= cpu.V[third_nibl];
                        cpu.V[0xF] = 1;
                    }
                    cpu.PC += 2;
                    break;
                case 6:
                    cpu.V[0xF] = cpu.V[third_nibl] & 1;
                    cpu.V[second_nibl] = cpu.V[third_nibl] >> 1;
                    cpu.PC += 2;
                    break;
                case 7:
                    if (cpu.V[third_nibl] > cpu.V[second_nibl]) {
                        cpu.V[second_nibl] -= cpu.V[third_nibl];
                        cpu.V[0xF] = 0;
                    }
                    else {
                        cpu.V[second_nibl] -= cpu.V[third_nibl];
                        cpu.V[0xF] = 1;
                    }
                    cpu.PC += 2;
                    break;
                case 0xE:
                    cpu.V[0xF] = (cpu.V[third_nibl] >> 7) & 1;
                    cpu.V[second_nibl] = cpu.V[third_nibl] << 1;
                    cpu.PC += 2;
                    break;
                break;
                }
                break;
            case 9:
                if (fourth_nibl != 0) {
                    cpu.PC += 2;
                    qDebug() << "Unknow opcode" << Qt::hex << RAM[cpu.PC] << RAM[cpu.PC + 1];
                    break;
                }
                if (cpu.V[second_nibl] != cpu.V[third_nibl]) {
                    cpu.PC += 4;
                }
                else cpu.PC += 2;
                break;
            case 0xA:
                cpu.IR = ((second_nibl & 0xF) << 8) | ((third_nibl & 0xF) << 4) | (fourth_nibl & 0xF);//0x400 | 0x70 | 0xD 0x47D
                cpu.PC += 2;
                break;
            case 0xB:
                cpu.PC = (((second_nibl & 0xF) << 8) | ((third_nibl & 0xF) << 4) | (fourth_nibl & 0xF)) + cpu.V[0];
                break;
            case 0xC:
                cpu.V[second_nibl] = (rand() % 256) & ((third_nibl<<4) | fourth_nibl);
                cpu.PC += 2;
                break;
            case 0xD:
                cpu.V[0xF] = 0;
                for (int i = 0; i < fourth_nibl;i++) {
                    uint8_t spriteByte = RAM[cpu.IR+i];
                    for (int col = 0; col < 8; col++) {
                        if ((spriteByte >> (7 - col)) & 1) {
                            if (window.getScreen()[(cpu.V[third_nibl] + i) % 32][(cpu.V[second_nibl] + col) % 64]) {
                                cpu.V[0xF] = 1;
                            }
                            auto screen = window.getScreen();
                            screen[(cpu.V[third_nibl]+i)%32][(cpu.V[second_nibl]+col)%64] ^= 1;
                            window.setScreen(screen);
                        }
                    }
                    
                    //window.paintSprite(cpu.V[second_nibl], cpu.V[third_nibl] + i, RAM[cpu.IR + i]);
                }
                cpu.PC += 2;
                break;
            case 0xE:
                if (third_nibl == 0x9 && fourth_nibl == 0xE) {
                    if (window.getKey(cpu.V[second_nibl]&0x0F)) {
                        cpu.PC += 4;
                    }
                    else {
                        cpu.PC += 2;
                    }
                }
                else if (third_nibl == 0xA && fourth_nibl == 0x1) {
                    if (!window.getKey(cpu.V[second_nibl] & 0x0F)) {
                        cpu.PC += 4;
                    }
                    else {
                        cpu.PC += 2;
                    }
                }
                else {
                    qDebug() << "Unknow opcode" << Qt::hex << RAM[cpu.PC] << RAM[cpu.PC + 1];
                    cpu.PC += 2;
                }
                break;
            case 0xF:
                switch (third_nibl)
                {
                case 0:
                    switch (fourth_nibl) {
                    case 7:
                        cpu.V[second_nibl] = delayTimer;
                        cpu.PC += 2;
                        break;
                    case 0xA:
                        waitPressed = true;
                        while (waitPressed) {
                            QCoreApplication::processEvents();
                        }
                        cpu.V[second_nibl] = indexKey;
                        cpu.PC += 2;
                        break;
                    }
                    break;
                case 1:
                    switch (fourth_nibl)
                    {
                    case 5:
                        delayTimer = cpu.V[second_nibl];
                        cpu.PC += 2;
                        break;
                    case 8:
                        soundTimer = cpu.V[second_nibl];
                        cpu.PC += 2;
                        break;
                    case 0xE:
                        cpu.IR += cpu.V[second_nibl];
                        cpu.PC += 2;
                        break;
                    }
                    break;
                case 2:
                    cpu.IR = (cpu.V[second_nibl] & 0x0F)*5;
                    cpu.PC += 2;
                    break;
                case 3:
                    RAM[cpu.IR] = (cpu.V[second_nibl] / 100) % 10;
                    RAM[cpu.IR+1] = (cpu.V[second_nibl] / 10) % 10;
                    RAM[cpu.IR+2] = cpu.V[second_nibl] % 10;
                    cpu.PC += 2;
                    break;
                case 5:
                    for (int i = 0; i < second_nibl+1; i++) {
                        RAM[cpu.IR+i] = cpu.V[i];
                    }
                    cpu.IR += second_nibl + 1;
                    cpu.PC += 2;
                    break;
                case 6:
                    for (int i = 0; i < second_nibl+1; i++) {
                        cpu.V[i] = RAM[cpu.IR+i];
                    }
                    cpu.IR += second_nibl + 1;
                    cpu.PC += 2;
                    break;
                }
                break;
        }
    }
}
