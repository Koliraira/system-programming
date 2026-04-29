#ifndef DICE_H
#define DICE_H

// Функция для броска кубика (возвращает число от 1 до 6)
extern int roll_dice();

// Функция для броска нескольких кубиков
extern int roll_multiple_dice(int count, int* results);

#endif