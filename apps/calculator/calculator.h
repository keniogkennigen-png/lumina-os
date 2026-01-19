/*
 * LuminaOS Calculator Header
 * Scientific calculator with Windows 11 Fluent Design
 */

#ifndef __CALCULATOR_H
#define __CALCULATOR_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * Calculator modes
 */
typedef enum {
    MODE_BASIC = 0,
    MODE_SCIENTIFIC,
    MODE_PROGRAMMER
} calc_mode_t;

/*
 * Angle mode for trigonometric functions
 */
typedef enum {
    ANGLE_DEG = 0,  /* Degrees */
    ANGLE_RAD       /* Radians */
} angle_mode_t;

/*
 * Operations
 */
typedef enum {
    OP_NONE = 0,
    OP_ADD,
    OP_SUBTRACT,
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_POWER,
    OP_SQRT,
    OP_SIN,
    OP_COS,
    OP_TAN,
    OP_LN,
    OP_LOG,
    OP_SQUARE,
    OP_RECIPROCAL
} operation_t;

/*
 * Button IDs
 */
typedef enum {
    /* Number buttons */
    BUTTON_0 = 0,
    BUTTON_1,
    BUTTON_2,
    BUTTON_3,
    BUTTON_4,
    BUTTON_5,
    BUTTON_6,
    BUTTON_7,
    BUTTON_8,
    BUTTON_9,

    /* Decimal and sign */
    BUTTON_DECIMAL,
    BUTTON_SIGN,
    BUTTON_PERCENT,

    /* Basic operations */
    BUTTON_ADD,
    BUTTON_SUBTRACT,
    BUTTON_MULTIPLY,
    BUTTON_DIVIDE,

    /* Scientific operations */
    BUTTON_SIN,
    BUTTON_COS,
    BUTTON_TAN,
    BUTTON_LN,
    BUTTON_LOG,
    BUTTON_SQRT,
    BUTTON_POW,
    BUTTON_PI,
    BUTTON_LPAREN,
    BUTTON_RPAREN,

    /* Control buttons */
    BUTTON_EQUAL,
    BUTTON_CLEAR,
    BUTTON_BACKSPACE,

    /* Memory buttons */
    BUTTON_MC,
    BUTTON_MR,
    BUTTON_MS,
    BUTTON_MPLUS,
    BUTTON_MMINUS,

    /* Mode buttons */
    BUTTON_SCIENTIFIC,
    BUTTON_BASIC,
    BUTTON_DEG,
    BUTTON_RAD
} button_id_t;

/*
 * Button layout
 */
typedef struct {
    button_id_t id;
    const char *label;
    int mode;           /* Mode this button belongs to (0 = basic, 1 = scientific) */
    int row;
    int col;
    int row_span;
    int col_span;
} button_layout_t;

/*
 * History entry
 */
typedef struct {
    double a;
    operation_t op;
    double b;
    double result;
} history_entry_t;

/*
 * Calculator configuration
 */
typedef struct {
    int display_width;
    int display_height;
    bool show_thousands_separator;
    int decimal_places;
    bool use_scientific_notation;
} calc_config_t;

/*
 * Calculator state
 */
typedef struct {
    /* Display values */
    double display_value;
    double previous_value;
    double memory_value;

    /* Operations */
    operation_t current_op;
    operation_t pending_op;

    /* State flags */
    bool new_entry;
    bool error_state;
    const char *error_message;

    /* Mode settings */
    calc_mode_t mode;
    angle_mode_t angle_mode;
    int paren_count;

    /* Display configuration */
    int digits;
    int decimal_places;

    /* Expression buffer */
    char expr_buffer[256];
    size_t expr_length;

    /* Button layout */
    button_layout_t *layout;
    size_t layout_size;

    /* History */
    history_entry_t history[MAX_HISTORY];
    size_t history_count;
    size_t history_head;

    /* Configuration */
    calc_config_t config;

    /* Status */
    const char *status_message;

    /* Application reference */
    void *app;
} calculator_t;

/*
 * Maximums
 */
#define MAX_DIGITS       20
#define MAX_HISTORY      50
#define MAX_PAREN_DEPTH  10

/*
 * Function declarations
 */
int calculator_init(calculator_t *calc, int argc, char **argv);
void calculator_main(calculator_t *calc, int argc, char **argv);
void calculator_cleanup(calculator_t *calc);

void calculator_press_button(calculator_t *calc, button_id_t button);

void calculator_input_digit(calculator_t *calc, int digit);
void calculator_input_decimal(calculator_t *calc);
void calculator_toggle_sign(calculator_t *calc);
void calculator_percent(calculator_t *calc);

void calculator_set_operation(calculator_t *calc, operation_t op);
void calculator_unary_op(calculator_t *calc, operation_t op);
void calculator_input_constant(calculator_t *calc, double value);
void calculator_calculate(calculator_t *calc);

void calculator_clear(calculator_t *calc);
void calculator_backspace(calculator_t *calc);

void calculator_set_mode(calculator_t *calc, calc_mode_t mode);
void calculator_set_angle_mode(calculator_t *calc, angle_mode_t mode);

void calculator_memory_clear(calculator_t *calc);
void calculator_memory_store(calculator_t *calc);
void calculator_memory_recall(calculator_t *calc);
void calculator_memory_add(calculator_t *calc);
void calculator_memory_subtract(calculator_t *calc);

void calculator_open_paren(calculator_t *calc);
void calculator_close_paren(calculator_t *calc);

void calculator_error(calculator_t *calc, const char *msg);
void calculator_set_status(calculator_t *calc, const char *msg);

/*
 * Display functions
 */
void calculator_get_display_string(calculator_t *calc, char *buf, size_t len);
void calculator_get_expression_string(calculator_t *calc, char *buf, size_t len);

/*
 * History functions
 */
void calculator_add_history(calculator_t *calc, double a, operation_t op,
                            double b, double result);
bool calculator_get_history(calculator_t *calc, size_t index,
                            history_entry_t *entry);
size_t calculator_get_history_count(calculator_t *calc);
void calculator_clear_history(calculator_t *calc);

/*
 * Utility functions
 */
void calculator_format_number(calculator_t *calc, char *buf, size_t len,
                               double value);
const char *calculator_get_op_string(operation_t op);
double calculator_get_value(calculator_t *calc);

/*
 * Paint function for UI integration
 */
void calculator_paint(calculator_t *calc, painter_t *painter,
                      int x, int y, int width, int height);

/*
 * Event handlers
 */
void calculator_on_key(calculator_t *calc, int key, bool pressed);
void calculator_on_click(calculator_t *calc, int x, int y);
void calculator_on_resize(calculator_t *calc, int width, int height);

/*
 * Configuration
 */
void calculator_load_config(calculator_t *calc, calc_config_t *config);
void calculator_save_config(calculator_t *calc, calc_config_t *config);

/*
 * Unit conversion
 */
typedef enum {
    UNIT_LENGTH = 0,
    UNIT_MASS,
    UNIT_TEMPERATURE,
    UNIT_VOLUME,
    UNIT_AREA,
    UNIT_TIME,
    UNIT_DATA
} unit_category_t;

typedef enum {
    /* Length */
    UNIT_METER = 0,
    UNIT_KILOMETER,
    UNIT_CENTIMETER,
    UNIT_MILLIMETER,
    UNIT_MILE,
    UNIT_YARD,
    UNIT_FOOT,
    UNIT_INCH,

    /* Temperature */
    UNIT_CELSIUS,
    UNIT_FAHRENHEIT,
    UNIT_KELVIN,

    /* Mass */
    UNIT_KILOGRAM,
    UNIT_GRAM,
    UNIT_MILLIGRAM,
    UNIT_POUND,
    UNIT_OUNCE
} unit_t;

void calculator_convert_units(calculator_t *calc, unit_category_t category,
                              unit_t from, unit_t to, double value,
                              double *result);
void calculator_get_unit_string(calculator_t *calc, unit_category_t category,
                                unit_t unit, char *buf, size_t len);

/*
 * Constants
 */
#define CALCULATOR_E      2.71828182845904523536
#define CALCULATOR_PI     3.14159265358979323846
#define CALCULATOR_PHI    1.61803398874989484820

/*
 * External declarations
 */
extern calculator_t *calculator_instance;

#endif /* __CALCULATOR_H */
