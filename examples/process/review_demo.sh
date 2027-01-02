#!/bin/bash
# Makes a repository with a branch to review, then the same branch after rework.
# Usage: review_demo.sh <empty directory>
# The fixed names and dates give the same commit ids on every run.
set -eu
dir=${1:?usage: review_demo.sh <directory>}
mkdir -p "$dir"
cd "$dir"
git init -q -b main
git config user.name "Demo"
git config user.email "demo@example.com"
export GIT_AUTHOR_DATE="2026-01-05T09:00:00Z" GIT_COMMITTER_DATE="2026-01-05T09:00:00Z"

printf 'int wait_ready(void)\n{\n    return 0;\n}\n' >uart.c
git add uart.c
git commit -q -m "feat: uart driver skeleton"

git switch -q -c feat/uart-send
cat >uart.c <<'C'
int wait_ready(void)
{
    while (!(UART->SR & SR_TXE)) {
    }
    return 0;
}

void uart_send(uint8_t byte)
{
    wait_ready();
    UART->DR = byte;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        uart_send((uint8_t)*text);
        text++;
    }
}

void uart_init(uint32_t clock_hz, uint32_t baud)
{
    UART->BRR = clock_hz / baud;
    UART->CR = CR_ENABLE | CR_TRANSMIT;
}
C
git commit -q -am "feat: send text over the uart"

# The reviewer asks for a time limit. The author amends the commit.
git tag first-review
cat >uart.c <<'C'
int wait_ready(void)
{
    for (uint32_t tries = 0; tries < READY_TRIES; tries++) {
        if (UART->SR & SR_TXE) {
            return 0;
        }
    }
    return -1;
}

void uart_send(uint8_t byte)
{
    wait_ready();
    UART->DR = byte;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        uart_send((uint8_t)*text);
        text++;
    }
}

void uart_init(uint32_t clock_hz, uint32_t baud)
{
    UART->BRR = clock_hz / baud;
    UART->CR = CR_ENABLE | CR_TRANSMIT;
}
C
git commit -q -am "feat: send text over the uart" --amend
