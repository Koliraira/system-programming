section .text
global roll_dice
global roll_multiple_dice

extern rand
extern srand
extern time

roll_dice:
    push rbp
    mov rbp, rsp
    
    ; Вызываем rand()
    call rand
    
    ; Делим на 6 и берем остаток (0-5)
    mov ecx, 6
    xor edx, edx
    div ecx
    
    ; Добавляем 1 (1-6)
    inc edx
    mov eax, edx
    
    pop rbp
    ret

roll_multiple_dice:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    
    ; rdi = count, rsi = results pointer
    mov r12, rdi    ; сохраняем count
    mov r13, rsi    ; сохраняем указатель на результаты
    
    ; Инициализируем генератор случайных чисел
    xor rdi, rdi
    call time
    mov rdi, rax
    call srand
    
    mov r14, 0      ; индекс
.loop:
    cmp r14, r12
    jge .end_loop
    
    call rand
    
    ; Делим на 6 и берем остаток (0-5)
    mov ecx, 6
    xor edx, edx
    div ecx
    
    ; Добавляем 1 (1-6)
    inc edx
    
    ; Сохраняем результат в массив
    mov [r13 + r14*4], edx
    
    inc r14
    jmp .loop
    
.end_loop:
    mov eax, r12d   ; возвращаем количество брошенных кубиков
    
    pop r14
    pop r13
    pop r12
    pop rbp
    ret