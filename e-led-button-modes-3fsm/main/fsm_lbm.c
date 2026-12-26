#include "stddef.h"
#include "fsm.h"
#include <stdlib.h>
#include "app_driver.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

struct lbm_fsm_t {
	fsm_t fsm;
	int* boton; // puntero porque la ISR y la fsm tienen que acceder a la misma copia de la variable
	int gpio; // no es un puntero si es una constante o una variable interna de la fsm
	TickType_t next;
	int T_med;
	int estado_actual_luz;
} ;
typedef struct lbm_fsm_t lbm_fsm_t;

static int comprueba_boton (fsm_t* this) {
	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) this;
	return *lbm_fsm->boton;
}

static void luz_on_next_ack (fsm_t* this) {
	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) this;
	app_driver_luz_set(lbm_fsm->gpio, (lbm_fsm->estado_actual_luz=1));
	lbm_fsm->next = xTaskGetTickCount() + pdMS_TO_TICKS(lbm_fsm->T_med);
	*lbm_fsm->boton = 0;
}

static void luz_on_and_ack (fsm_t* this) {
	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) this;
	app_driver_luz_set(lbm_fsm->gpio, (lbm_fsm->estado_actual_luz=1));
	*lbm_fsm->boton = 0;
}

static void luz_off_and_ack (fsm_t* this) {
	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) this;
	app_driver_luz_set(lbm_fsm->gpio, (lbm_fsm->estado_actual_luz=0));
	*lbm_fsm->boton = 0;
}

static int comprueba_tiempo (fsm_t* this) {
 	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) this;
 	return xTaskGetTickCount() >= lbm_fsm->next;
}

static void luz_toggle_and_wait (fsm_t* this) {
	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) this;
	app_driver_luz_set(lbm_fsm->gpio, (lbm_fsm->estado_actual_luz = !lbm_fsm->estado_actual_luz));
	lbm_fsm->next = lbm_fsm->next + pdMS_TO_TICKS(lbm_fsm->T_med);
}

fsm_t*
fsm_new_led_button_modes(int* boton, int T_med, int gpio)
{
	static fsm_trans_t tt[] = {
		{ 0, comprueba_boton, 1, luz_on_next_ack },
		{ 1, comprueba_tiempo, 1, luz_toggle_and_wait },
		{ 1, comprueba_boton, 2, luz_on_and_ack },
		{ 2, comprueba_boton, 0, luz_off_and_ack },
		{ -1, NULL, -1, NULL }
	};
	lbm_fsm_t* lbm_fsm = (lbm_fsm_t*) malloc (sizeof (lbm_fsm_t)); 
	fsm_init ((fsm_t*) lbm_fsm, tt); 
	lbm_fsm->boton = boton;
	lbm_fsm->next = xTaskGetTickCount();
	lbm_fsm -> T_med = T_med;
	lbm_fsm->estado_actual_luz= 0;
	lbm_fsm->gpio = gpio;
	return (fsm_t*) lbm_fsm;
}

