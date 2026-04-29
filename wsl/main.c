#include <stdio.h>
#include <stdlib.h>
#include "dice.h"

int main() {
    printf("🎲 Игра в кубики! 🎲\n\n");
    
    // Бросок одного кубика
    int result = roll_dice();
    printf("Бросок одного кубика: %d\n", result);
    
    // Бросок нескольких кубиков
    int count = 3;
    int* results = malloc(count * sizeof(int));
    
    if (results == NULL) {
        printf("Ошибка выделения памяти!\n");
        return 1;
    }
    
    int thrown = roll_multiple_dice(count, results);
    
    printf("Бросок %d кубиков:\n", thrown);
    for (int i = 0; i < thrown; i++) {
        printf("Кубик %d: %d\n", i + 1, results[i]);
    }
    
    // Сумма бросков
    int sum = 0;
    for (int i = 0; i < thrown; i++) {
        sum += results[i];
    }
    printf("Сумма: %d\n", sum);
    
    free(results);
    
    // Игра: угадай сумму
    printf("\n Попробуйте угадать сумму броска 2 кубиков!\n");
    
    int guess;
    printf("Ваше предположение (от 2 до 12): ");
    scanf("%d", &guess);
    
    int dice_results[2];
    roll_multiple_dice(2, dice_results);
    
    int actual_sum = dice_results[0] + dice_results[1];
    printf("Выпало: %d + %d = %d\n", dice_results[0], dice_results[1], actual_sum);
    
    if (guess == actual_sum) {
        printf(" Поздравляем! Вы угадали!\n");
    } else {
        printf(" Не угадали. Попробуйте еще раз!\n");
    }
    
    return 0;
}