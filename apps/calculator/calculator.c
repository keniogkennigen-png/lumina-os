/*
 * LuminaOS Calculator Application
 * Scientific calculator with Windows 11 Fluent Design
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "apps/calculator/calculator.h"
#include "kernel/drivers/vga.h"
#include "kernel/mm/memory.h"

/* Calculator instance */
static calculator_t *calc_instance = NULL;

/* Button layout definitions */
static button_layout_t scientific_layout[] = {
    {BUTTON_SIN, "sin", 1, 1, 1, 1},
    {BUTTON_COS, "cos", 1, 1, 2, 1},
    {BUTTON_TAN, "tan", 1, 1, 3, 1},
    {BUTTON_LN, "ln", 1, 1, 4, 1},
    {BUTTON_LOG, "log", 1, 1, 5, 1},
    {BUTTON_SQRT, "√", 1, 1, 6, 1},
    {BUTTON_POW, "^", 1, 1, 7, 1},
    {BUTTON_PI, "π", 1, 1, 8, 1},
    {BUTTON_LPAREN, "(", 1, 2, 1, 1},
    {BUTTON_RPAREN, ")", 1, 2, 2, 1},
    {BUTTON_CLEAR, "AC", 1, 2, 3, 1},
    {BUTTON_BACKSPACE, "⌫", 1, 2, 4, 1},
    {BUTTON_DIVIDE, "÷", 1, 2, 5, 1},
    {BUTTON_MULTIPLY, "×", 1, 2, 6, 1},
    {BUTTON_SUBTRACT, "−", 1, 2, 7, 1},
    {BUTTON_ADD, "+", 1, 2, 8, 1},
    {BUTTON_7, "7", 1, 3, 1, 1},
    {BUTTON_8, "8", 1, 3, 2, 1},
    {BUTTON_9, "9", 1, 3, 3, 1},
    {BUTTON_4, "4", 1, 4, 1, 1},
    {BUTTON_5, "5", 1, 4, 2, 1},
    {BUTTON_6, "6", 1, 4, 3, 1},
    {BUTTON_1, "1", 1, 5, 1, 1},
    {BUTTON_2, "2", 1, 5, 2, 1},
    {BUTTON_3, "3", 1, 5, 3, 1},
    {BUTTON_0, "0", 2, 6, 1, 2},
    {BUTTON_DECIMAL, ".", 1, 6, 3, 1},
    {BUTTON_EQUAL, "=", 1, 6, 4, 1},
};

static button_layout_t basic_layout[] = {
    {BUTTON_CLEAR, "AC", 1, 1, 1, 1},
    {BUTTON_SIGN, "±", 1, 1, 2, 1},
    {BUTTON_PERCENT, "%", 1, 1, 3, 1},
    {BUTTON_DIVIDE, "÷", 1, 1, 4, 1},
    {BUTTON_7, "7", 1, 2, 1, 1},
    {BUTTON_8, "8", 1, 2, 2, 1},
    {BUTTON_9, "9", 1, 2, 3, 1},
    {BUTTON_MULTIPLY, "×", 1, 2, 4, 1},
    {BUTTON_4, "4", 1, 3, 1, 1},
    {BUTTON_5, "5", 1, 3, 2, 1},
    {BUTTON_6, "6", 1, 3, 3, 1},
    {BUTTON_SUBTRACT, "−", 1, 3, 4, 1},
    {BUTTON_1, "1", 1, 4, 1, 1},
    {BUTTON_2, "2", 1, 4, 2, 1},
    {BUTTON_3, "3", 1, 4, 3, 1},
    {BUTTON_ADD, "+", 1, 4, 4, 1},
    {BUTTON_0, "0", 2, 5, 1, 2},
    {BUTTON_DECIMAL, ".", 1, 5, 3, 1},
    {BUTTON_EQUAL, "=", 1, 5, 4, 1},
};

/*
 * Initialize calculator
 */
int calculator_init(calculator_t *calc, int argc, char **argv) {
    if (!calc) {
        return -1;
    }

    memset(calc, 0, sizeof(calculator_t));

    /* Set default values */
    calc->display_value = 0.0;
    calc->previous_value = 0.0;
    calc->memory_value = 0.0;
    calc->current_op = OP_NONE;
    calc->pending_op = OP_NONE;
    calc->new_entry = true;
    calc->error_state = false;
    calc->mode = MODE_BASIC;
    calc->angle_mode = ANGLE_DEG;

    /* Initialize expression buffer */
    calc->expr_buffer[0] = '\0';
    calc->expr_length = 0;

    /* Configure display */
    calc->digits = 15;
    calc->decimal_places = 10;

    /* Set button layout based on mode */
    if (calc->mode == MODE_BASIC) {
        calc->layout = basic_layout;
        calc->layout_size = sizeof(basic_layout) / sizeof(button_layout_t);
    } else {
        calc->layout = scientific_layout;
        calc->layout_size = sizeof(scientific_layout) / sizeof(button_layout_t);
    }

    /* Initialize history */
    calc->history_count = 0;
    calc->history_head = 0;

    calc_instance = calc;
    return 0;
}

/*
 * Calculator main function
 */
void calculator_main(calculator_t *calc, int argc, char **argv) {
    calculator_set_status(calc, "Ready - Enter numbers and operations");
}

/*
 * Cleanup calculator
 */
void calculator_cleanup(calculator_t *calc) {
    if (!calc) {
        return;
    }

    /* Free history if allocated */
    if (calc->history) {
        kfree(calc->history);
    }

    calc_instance = NULL;
}

/*
 * Button handler
 */
void calculator_press_button(calculator_t *calc, button_id_t button) {
    if (!calc || calc->error_state) {
        return;
    }

    /* Clear error on any button except error */
    if (calc->error_state) {
        if (button == BUTTON_CLEAR) {
            calculator_clear(calc);
        }
        return;
    }

    switch (button) {
    /* Number buttons */
    case BUTTON_0:
    case BUTTON_1:
    case BUTTON_2:
    case BUTTON_3:
    case BUTTON_4:
    case BUTTON_5:
    case BUTTON_6:
    case BUTTON_7:
    case BUTTON_8:
    case BUTTON_9:
        calculator_input_digit(calc, button - BUTTON_0);
        break;

    case BUTTON_DECIMAL:
        calculator_input_decimal(calc);
        break;

    case BUTTON_SIGN:
        calculator_toggle_sign(calc);
        break;

    case BUTTON_PERCENT:
        calculator_percent(calc);
        break;

    /* Operation buttons */
    case BUTTON_ADD:
        calculator_set_operation(calc, OP_ADD);
        break;

    case BUTTON_SUBTRACT:
        calculator_set_operation(calc, OP_SUBTRACT);
        break;

    case BUTTON_MULTIPLY:
        calculator_set_operation(calc, OP_MULTIPLY);
        break;

    case BUTTON_DIVIDE:
        calculator_set_operation(calc, OP_DIVIDE);
        break;

    case BUTTON_POW:
        calculator_set_operation(calc, OP_POWER);
        break;

    case BUTTON_SQRT:
        calculator_unary_op(calc, OP_SQRT);
        break;

    case BUTTON_SIN:
        calculator_unary_op(calc, OP_SIN);
        break;

    case BUTTON_COS:
        calculator_unary_op(calc, OP_COS);
        break;

    case BUTTON_TAN:
        calculator_unary_op(calc, OP_TAN);
        break;

    case BUTTON_LN:
        calculator_unary_op(calc, OP_LN);
        break;

    case BUTTON_LOG:
        calculator_unary_op(calc, OP_LOG);
        break;

    case BUTTON_PI:
        calculator_input_constant(calc, M_PI);
        break;

    case BUTTON_LPAREN:
        calculator_open_paren(calc);
        break;

    case BUTTON_RPAREN:
        calculator_close_paren(calc);
        break;

    case BUTTON_EQUAL:
        calculator_calculate(calc);
        break;

    case BUTTON_CLEAR:
        calculator_clear(calc);
        break;

    case BUTTON_BACKSPACE:
        calculator_backspace(calc);
        break;

    /* Memory operations */
    case BUTTON_MC:
        calculator_memory_clear(calc);
        break;

    case BUTTON_MR:
        calculator_memory_recall(calc);
        break;

    case BUTTON_MS:
        calculator_memory_store(calc);
        break;

    case BUTTON_MPLUS:
        calculator_memory_add(calc);
        break;

    case BUTTON_MMINUS:
        calculator_memory_subtract(calc);
        break;

    /* Mode switching */
    case BUTTON_SCIENTIFIC:
        calculator_set_mode(calc, MODE_SCIENTIFIC);
        break;

    case BUTTON_BASIC:
        calculator_set_mode(calc, MODE_BASIC);
        break;

    case BUTTON_DEG:
        calculator_set_angle_mode(calc, ANGLE_DEG);
        break;

    case BUTTON_RAD:
        calculator_set_angle_mode(calc, ANGLE_RAD);
        break;

    default:
        break;
    }
}

/*
 * Input digit
 */
void calculator_input_digit(calculator_t *calc, int digit) {
    if (calc->new_entry) {
        calc->display_value = digit;
        calc->new_entry = false;
    } else {
        /* Check for overflow */
        if (calc->digits < MAX_DIGITS) {
            calc->display_value = calc->display_value * 10 + digit;
            calc->digits++;
        }
    }
}

/*
 * Input decimal point
 */
void calculator_input_decimal(calculator_t *calc) {
    if (calc->new_entry) {
        calc->display_value = 0.0;
        calc->decimal_places = 1;
        calc->new_entry = false;
    } else if (calc->decimal_places == 0) {
        calc->decimal_places = 1;
    }
}

/*
 * Toggle sign
 */
void calculator_toggle_sign(calculator_t *calc) {
    calc->display_value = -calc->display_value;
}

/*
 * Convert to percentage
 */
void calculator_percent(calculator_t *calc) {
    calc->display_value = calc->display_value / 100.0;
}

/*
 * Set operation
 */
void calculator_set_operation(calculator_t *calc, operation_t op) {
    /* Calculate pending operation if any */
    if (calc->pending_op != OP_NONE && !calc->new_entry) {
        calculator_calculate(calc);
    }

    calc->previous_value = calc->display_value;
    calc->pending_op = op;
    calc->new_entry = true;
    calc->digits = 0;

    /* Update expression */
    calculator_update_expression(calc);
}

/*
 * Perform unary operation
 */
void calculator_unary_op(calculator_t *calc, operation_t op) {
    switch (op) {
    case OP_SQRT:
        if (calc->display_value < 0) {
            calculator_error(calc, "Error");
            return;
        }
        calc->display_value = sqrt(calc->display_value);
        break;

    case OP_SIN:
        if (calc->angle_mode == ANGLE_DEG) {
            calc->display_value = sin(calc->display_value * M_PI / 180.0);
        } else {
            calc->display_value = sin(calc->display_value);
        }
        break;

    case OP_COS:
        if (calc->angle_mode == ANGLE_DEG) {
            calc->display_value = cos(calc->display_value * M_PI / 180.0);
        } else {
            calc->display_value = cos(calc->display_value);
        }
        break;

    case OP_TAN:
        if (calc->angle_mode == ANGLE_DEG) {
            calc->display_value = tan(calc->display_value * M_PI / 180.0);
        } else {
            calc->display_value = tan(calc->display_value);
        }
        break;

    case OP_LN:
        if (calc->display_value <= 0) {
            calculator_error(calc, "Error");
            return;
        }
        calc->display_value = log(calc->display_value);
        break;

    case OP_LOG:
        if (calc->display_value <= 0) {
            calculator_error(calc, "Error");
            return;
        }
        calc->display_value = log10(calc->display_value);
        break;

    case OP_SQUARE:
        calc->display_value = calc->display_value * calc->display_value;
        break;

    case OP_RECIPROCAL:
        if (calc->display_value == 0) {
            calculator_error(calc, "Error");
            return;
        }
        calc->display_value = 1.0 / calc->display_value;
        break;

    default:
        break;
    }

    calc->new_entry = true;
    calculator_update_expression(calc);
}

/*
 * Input constant value
 */
void calculator_input_constant(calculator_t *calc, double value) {
    calc->display_value = value;
    calc->new_entry = false;
}

/*
 * Calculate result
 */
void calculator_calculate(calculator_t *calc) {
    double result = 0.0;
    bool error = false;

    switch (calc->pending_op) {
    case OP_ADD:
        result = calc->previous_value + calc->display_value;
        break;

    case OP_SUBTRACT:
        result = calc->previous_value - calc->display_value;
        break;

    case OP_MULTIPLY:
        result = calc->previous_value * calc->display_value;
        break;

    case OP_DIVIDE:
        if (calc->display_value == 0) {
            calculator_error(calc, "Error: Div by 0");
            error = true;
        } else {
            result = calc->previous_value / calc->display_value;
        }
        break;

    case OP_POWER:
        result = pow(calc->previous_value, calc->display_value);
        break;

    case OP_NONE:
        /* No pending operation, just return */
        return;

    default:
        break;
    }

    if (!error) {
        /* Add to history */
        calculator_add_history(calc, calc->previous_value,
                               calc->pending_op, calc->display_value, result);

        calc->previous_value = result;
        calc->display_value = result;
        calc->pending_op = OP_NONE;
        calc->new_entry = true;
        calc->digits = 0;
    } else {
        calc->error_state = true;
    }

    calculator_update_expression(calc);
}

/*
 * Clear calculator
 */
void calculator_clear(calculator_t *calc) {
    calc->display_value = 0.0;
    calc->previous_value = 0.0;
    calc->current_op = OP_NONE;
    calc->pending_op = OP_NONE;
    calc->new_entry = true;
    calc->error_state = false;
    calc->digits = 0;
    calc->decimal_places = 0;
    calc->expr_buffer[0] = '\0';
    calc->expr_length = 0;
}

/*
 * Backspace
 */
void calculator_backspace(calculator_t *calc) {
    if (calc->new_entry || calc->digits == 0) {
        return;
    }

    double new_val = (int)(calc->display_value / 10);
    calc->display_value = new_val;
    calc->digits--;

    if (calc->digits == 0) {
        calc->new_entry = true;
    }
}

/*
 * Set calculator mode
 */
void calculator_set_mode(calculator_t *calc, calc_mode_t mode) {
    calc->mode = mode;

    if (mode == MODE_BASIC) {
        calc->layout = basic_layout;
        calc->layout_size = sizeof(basic_layout) / sizeof(button_layout_t);
    } else {
        calc->layout = scientific_layout;
        calc->layout_size = sizeof(scientific_layout) / sizeof(button_layout_t);
    }

    calculator_clear(calc);
}

/*
 * Set angle mode
 */
void calculator_set_angle_mode(calculator_t *calc, angle_mode_t mode) {
    calc->angle_mode = mode;
}

/*
 * Error state
 */
void calculator_error(calculator_t *calc, const char *msg) {
    calc->error_state = true;
    calc->error_message = msg;
}

/*
 * Memory operations
 */
void calculator_memory_clear(calculator_t *calc) {
    calc->memory_value = 0.0;
}

void calculator_memory_store(calculator_t *calc) {
    calc->memory_value = calc->display_value;
}

void calculator_memory_recall(calculator_t *calc) {
    calc->display_value = calc->memory_value;
    calc->new_entry = false;
}

void calculator_memory_add(calculator_t *calc) {
    calc->memory_value += calc->display_value;
}

void calculator_memory_subtract(calculator_t *calc) {
    calc->memory_value -= calc->display_value;
}

/*
 * Parentheses handling
 */
void calculator_open_paren(calculator_t *calc) {
    calc->paren_count++;
    calculator_update_expression(calc);
}

void calculator_close_paren(calculator_t *calc) {
    if (calc->paren_count > 0) {
        calc->paren_count--;
        calculator_calculate(calc);
    }
    calculator_update_expression(calc);
}

/*
 * Update expression buffer
 */
void calculator_update_expression(calculator_t *calc) {
    calc->expr_length = 0;

    /* Add previous value and operation */
    if (calc->pending_op != OP_NONE) {
        calculator_format_number(calc, calc->expr_buffer + calc->expr_length,
                                  sizeof(calc->expr_buffer) - calc->expr_length,
                                  calc->previous_value);
        calc->expr_length += strlen(calc->expr_buffer + calc->expr_length);

        const char *op_str = calculator_get_op_string(calc->pending_op);
        size_t op_len = strlen(op_str);
        if (calc->expr_length + op_len < sizeof(calc->expr_buffer)) {
            strcpy(calc->expr_buffer + calc->expr_length, op_str);
            calc->expr_length += op_len;
        }
    }

    /* Add open parentheses */
    for (int i = 0; i < calc->paren_count && calc->expr_length < sizeof(calc->expr_buffer) - 1; i++) {
        calc->expr_buffer[calc->expr_length++] = '(';
    }

    /* Add current value */
    calculator_format_number(calc, calc->expr_buffer + calc->expr_length,
                              sizeof(calc->expr_buffer) - calc->expr_length,
                              calc->display_value);
}

/*
 * Format number for display
 */
void calculator_format_number(calculator_t *calc, char *buf, size_t len,
                               double value) {
    if (isnan(value)) {
        strncpy(buf, "Error", len);
        return;
    }

    if (isinf(value)) {
        strncpy(buf, value > 0 ? "Infinity" : "-Infinity", len);
        return;
    }

    /* Use scientific notation for very large/small numbers */
    double abs_val = fabs(value);
    if (abs_val > 1e15 || (abs_val > 0 && abs_val < 1e-10)) {
        snprintf(buf, len, "%.10e", value);
    } else {
        snprintf(buf, len, "%.10f", value);

        /* Remove trailing zeros */
        char *p = buf + strlen(buf) - 1;
        while (p > buf && *p == '0') {
            *p = '\0';
            p--;
        }

        /* Remove trailing decimal point */
        if (p > buf && *p == '.') {
            *p = '\0';
        }
    }
}

/*
 * Get operation string
 */
const char *calculator_get_op_string(operation_t op) {
    switch (op) {
    case OP_ADD: return " + ";
    case OP_SUBTRACT: return " − ";
    case OP_MULTIPLY: return " × ";
    case OP_DIVIDE: return " ÷ ";
    case OP_POWER: return " ^ ";
    default: return "";
    }
}

/*
 * Get display string
 */
void calculator_get_display_string(calculator_t *calc, char *buf, size_t len) {
    if (calc->error_state) {
        strncpy(buf, calc->error_message ? calc->error_message : "Error", len);
        return;
    }

    calculator_format_number(calc, buf, len, calc->display_value);

    /* Add memory indicator if memory is set */
    if (calc->memory_value != 0.0) {
        size_t pos = strlen(buf);
        if (pos < len - 2) {
            buf[pos++] = ' ';
            buf[pos++] = 'M';
            buf[pos] = '\0';
        }
    }
}

/*
 * History management
 */
void calculator_add_history(calculator_t *calc, double a, operation_t op,
                            double b, double result) {
    if (calc->history_count < MAX_HISTORY) {
        calc->history_count++;
    }

    calc->history[calc->history_head].a = a;
    calc->history[calc->history_head].op = op;
    calc->history[calc->history_head].b = b;
    calc->history[calc->history_head].result = result;

    calc->history_head = (calc->history_head + 1) % MAX_HISTORY;
}

/*
 * Get history entry
 */
bool calculator_get_history(calculator_t *calc, size_t index,
                            history_entry_t *entry) {
    if (index >= calc->history_count) {
        return false;
    }

    size_t actual = (calc->history_head + MAX_HISTORY - calc->history_count + index) % MAX_HISTORY;
    *entry = calc->history[actual];
    return true;
}

/*
 * Set status message
 */
void calculator_set_status(calculator_t *calc, const char *msg) {
    calc->status_message = msg;
}
