.syntax unified
.cpu cortex-m4
.thumb

.text
.align 2

.global asm_starting_mana
.type asm_starting_mana, %function
.thumb_func

asm_starting_mana:
    cmp r0, #1  /*compares r0 content with 1; if it's 1, branch to easy_mode*/
    beq easy_mode

    movs r0, #50  /*else sets to a starting mana of 50 for hard mode*/
    b check_character

easy_mode:
    movs r0, #100  /*starting mana set to 100 for easy difficulty*/

check_character:
    cmp r1, #1
    bne mana_done   /*if the character is not chronos striker, it skips the bonus and jumps to mana_done*/

    adds r0, r0, #20 /*otherwisen if it is chronos striker, it adds the bonus*/

mana_done:
    bx lr /*link register; links to C execution when called.*/

.size asm_starting_mana, .-asm_starting_mana


.global asm_shot_success
.type asm_shot_success, %function
.thumb_func

asm_shot_success:

    cmp r1, #1
    bne check_playmaker

    /*Chronos needs exactly 45 degrees*/
    cmp r0, #45
    beq shot_good
    b shot_bad

check_playmaker:
    /*Playmaker needs 40 to 50 degrees*/
    cmp r0, #40
    blt shot_bad

    cmp r0, #50
    bgt shot_bad

shot_good:
    movs r0, #1
    bx lr

shot_bad:
    movs r0, #0
    bx lr

.size asm_shot_success, .-asm_shot_success
