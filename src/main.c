#include <string.h>
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

typedef struct {
	char field[3][3];
	struct {
		SDL_FPoint pos;
		bool clicked;
	} mouse;
	bool selectedByMouse;
	SDL_FPoint selection;
} sState;

sState state = {
	.field = {{0}},
	.mouse = {{0}},
	.selectedByMouse = false,
	.selection = {0},
};

#define FIELD_MARGIN 20
#define FIELD_GAP 10
#define FIELD_SIZE 110

#define AXIS_DEADZONE 8000

void flipField(SDL_FPoint field);
void moveSelection(int xAmount, int yAmount);
void initGame();

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
	SDL_SetAppMetadata(PROJECT_NAME, PROJECT_VERSION, "de.f4ke.bb");
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_CREATOR_STRING, "carstene1ns");
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_COPYRIGHT_STRING,
	                           "(c) 2025 carstene1ns, under ISC license");
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING, PROJECT_HOMEPAGE);
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");

#if DEBUG
	SDL_SetLogPriorities(SDL_LOG_PRIORITY_DEBUG);
#endif

	SDL_srand(0);

	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION, "Couldn't initialize SDL: %s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	if (!SDL_CreateWindowAndRenderer("Brain Breaker", WINDOW_WIDTH * 2, WINDOW_HEIGHT * 2,
	                                 0, &window, &renderer)) {
		SDL_LogCritical(SDL_LOG_CATEGORY_APPLICATION, "Couldn't create window/renderer: %s",
		                SDL_GetError());
		return SDL_APP_FAILURE;
	}
	// we want resolution independence
	SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT,
	                                 SDL_LOGICAL_PRESENTATION_LETTERBOX);

	// cool down the CPU
	SDL_SetHint("SDL_MAIN_CALLBACK_RATE", "60");

	initGame();

	return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
	// SDL will clean up the window/renderer, but always good to free our own resources
	SDL_DestroyWindow(window);
	SDL_DestroyRenderer(renderer);
	SDL_Quit();
}

// event handler
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
	switch (event->type) {
		case SDL_EVENT_QUIT:
			return SDL_APP_SUCCESS;
			break;

		case SDL_EVENT_MOUSE_MOTION:
			// scale position
			SDL_RenderCoordinatesFromWindow(renderer, event->motion.x, event->motion.y, &state.mouse.pos.x,
			                                &state.mouse.pos.y);
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			if (event->button.button == SDL_BUTTON_LEFT)
				state.mouse.clicked = true;
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (event->button.button == SDL_BUTTON_LEFT)
				state.mouse.clicked = false;
			break;

		case SDL_EVENT_GAMEPAD_REMOVED:
			SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "Gamepad removed.");
			SDL_Gamepad *pad = SDL_GetGamepadFromID(event->jdevice.which);
			if (pad)
				SDL_CloseGamepad(pad);
			break;
		case SDL_EVENT_GAMEPAD_ADDED:
			SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "Gamepad added.");
			SDL_OpenGamepad(event->jdevice.which);
			break;

		case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
			if (event->gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT ||
			        event->gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT)
				moveSelection(event->gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? -1 : 1, 0);

			if (event->gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_UP ||
			        event->gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_DOWN)
				moveSelection(0, event->gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_UP ? -1 : 1);

			if (event->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) {
				flipField(state.selection);
				state.selectedByMouse = false;
			}

			if (event->gbutton.button == SDL_GAMEPAD_BUTTON_START) {
				initGame();
			}
			break;
		case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
			int xAmount = 0, yAmount = 0;

			if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
				if (event->gaxis.value > AXIS_DEADZONE)
					xAmount++;
				else if (event->gaxis.value < -AXIS_DEADZONE)
					xAmount--;
			}

			if (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
				if (event->gaxis.value > AXIS_DEADZONE)
					yAmount++;
				else if (event->gaxis.value < -AXIS_DEADZONE)
					yAmount--;
			}

			if (xAmount != 0 || yAmount != 0) {
				moveSelection(xAmount, yAmount);
			}
		}
		break;

		case SDL_EVENT_KEY_DOWN: {
			if (event->key.scancode == SDL_SCANCODE_ESCAPE)
				return SDL_APP_SUCCESS;

			int xAmount = 0, yAmount = 0;

			if (event->key.scancode == SDL_SCANCODE_LEFT)
				xAmount--;
			if (event->key.scancode == SDL_SCANCODE_RIGHT)
				xAmount++;
			if (event->key.scancode == SDL_SCANCODE_UP)
				yAmount--;
			if (event->key.scancode == SDL_SCANCODE_DOWN)
				yAmount++;
			if (xAmount != 0 || yAmount != 0) {
				moveSelection(xAmount, yAmount);
			}

			if (event->key.scancode == SDL_SCANCODE_SPACE) {
				flipField(state.selection);
				state.selectedByMouse = false;
			}

			if (event->key.scancode == SDL_SCANCODE_R) {
				initGame();
			}
		}
		break;
	}

	return SDL_APP_CONTINUE;
}

void initGame() {
	SDL_LogDebug(SDL_LOG_CATEGORY_APPLICATION, "Resetting Game!");

	// clear field
	SDL_memset(state.field, '\0', sizeof(state.field));

	// 4 random flips
	for (int i = 0; i < 6; i++) {
		SDL_FPoint p = { SDL_rand(3), SDL_rand(3) };
		flipField(p);
	}

	// clear state
	state.mouse.pos.x = state.mouse.pos.y = 0;
	state.mouse.clicked = false;
	state.selectedByMouse = true;
	state.selection.x = state.selection.y = 0;
}

void moveSelection(int xAmount, int yAmount) {
	if (xAmount != 0) {
		state.selection.x += xAmount;
	}

	if (yAmount != 0) {
		state.selection.y += yAmount;
	}

	// skip middle
	if (state.selection.x == 1 && state.selection.y == 1) {
		if (xAmount != 0)
			state.selection.x += xAmount;
		else
			state.selection.y += yAmount;
	}

	state.selection.x = SDL_clamp(state.selection.x, 0, 2);
	state.selection.y = SDL_clamp(state.selection.y, 0, 2);
	state.selectedByMouse = false;
}

void makeRect(int x, int y, int w, int h, bool withBorder, SDL_FRect *rect) {
	SDL_assert(rect != NULL && "Passed NULL rect");

	rect->x = x * FIELD_SIZE + FIELD_GAP * (x + 1) + FIELD_MARGIN;
	rect->y = y * FIELD_SIZE + FIELD_GAP * (y + 1) + FIELD_MARGIN;
	rect->w = FIELD_SIZE * w;
	rect->h = FIELD_SIZE * h;

	// extend over gap
	if (withBorder) {
		rect->x -= FIELD_GAP;
		rect->y -= FIELD_GAP;
		rect->w += (w + 1) * FIELD_GAP;
		rect->h += (h + 1) * FIELD_GAP;
	}
}

#define COND_EDG ((x == 0 || x == 2) && (y == 0 || y == 2))
#define COND_COL ((x == 0 || x == 2) && y == 1)
#define COND_ROW ((y == 0 || y == 2) && x == 1)

SDL_FRect makeSelection(SDL_FPoint sel) {
	SDL_FRect result;

	float x = sel.x, y = sel.y;
	float w = 1.f, h = 1.f;

	if (COND_EDG) {
		// corners
		x = (x == 2) ? 1 : x;
		y = (y == 2) ? 1 : y;
		w = 2.f;
		h = 2.f;
	} else if (COND_COL) {
		// columns
		y = 0.f;
		h = 3.f;
	} else if (COND_ROW) {
		// rows
		x = 0.f;
		w = 3.f;
	}

	makeRect(x, y, w, h, true, &result);

	return result;
}

static inline void flip(char *field) {
	SDL_assert(field != NULL && "Passed NULL field");
	*field = !(*field);
}

void flipField(SDL_FPoint field) {
	int x = field.x, y = field.y;

	if (COND_EDG) {
		flip(&state.field[y][x]); // corner field
		flip(&state.field[1][1]); // center field
		flip(&state.field[y][1]); // center column
		flip(&state.field[1][x]); // center row
	} else if (COND_COL) {
		// column
		flip(&state.field[0][x]);
		flip(&state.field[1][x]);
		flip(&state.field[2][x]);
	} else if (COND_ROW) {
		// row
		flip(&state.field[y][0]);
		flip(&state.field[y][1]);
		flip(&state.field[y][2]);
	}
}

bool checkWin() {
	int check = 0;
	for (int i = 0; i < 3; i++) {
		check += state.field[i][0];
		check += state.field[i][1];
		check += state.field[i][2];
	}

	// all dark or all bright
	return (check == 0 || check == 9);
}

// logic
SDL_AppResult SDL_AppIterate(void *appstate) {
	// clear
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(renderer);

	// iterate field
	SDL_FRect rectsBright[9], rectsDark[9];
	int countBright = 0, countDark = 0;
	for (int y = 0; y < 3; y++) {
		for (int x = 0; x < 3; x++) {
			SDL_FRect *rect;
			if (state.field[y][x] == 1) {
				rect = &rectsBright[countBright++];
			} else {
				rect = &rectsDark[countDark++];
			}

			makeRect(x, y, 1, 1, false, rect);

			// skip middle
			if (!(x == 1 && y == 1) && SDL_PointInRectFloat(&state.mouse.pos, rect)) {
				state.selection.x = x;
				state.selection.y = y;
				state.selectedByMouse = true;
				if (state.mouse.clicked) {
					flipField(state.selection);
					state.mouse.clicked = false;
				}
			}
		}
	}

	// draw bright and dark rects
	SDL_SetRenderDrawColor(renderer, 200, 200, 255, SDL_ALPHA_OPAQUE);
	SDL_RenderFillRects(renderer, rectsBright, countBright);
	SDL_SetRenderDrawColor(renderer, 0, 0, 255, SDL_ALPHA_OPAQUE);
	SDL_RenderFillRects(renderer, rectsDark, countDark);

	// draw mouse selection
	SDL_FRect selectionRects[FIELD_GAP];
	selectionRects[0] = makeSelection(state.selection);
	for (int i = 1; i < FIELD_GAP; i++) {
		selectionRects[i].x = selectionRects[0].x + i;
		selectionRects[i].y = selectionRects[0].y + i;
		selectionRects[i].w = selectionRects[0].w - 2 * i;
		selectionRects[i].h = selectionRects[0].h - 2 * i;
	}
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50);
	SDL_RenderRects(renderer, selectionRects, FIELD_GAP);

	// draw keyboard/gamepad indicator
	if (!state.selectedByMouse) {
		SDL_FRect indicatorRect;
		makeRect(state.selection.x, state.selection.y, 1, 1, false, &indicatorRect);
		float amount = FIELD_SIZE / 3.f;
		indicatorRect.x += amount;
		indicatorRect.y += amount;
		indicatorRect.w -= 2 * amount;
		indicatorRect.h -= 2 * amount;
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 50);
		SDL_RenderFillRect(renderer, &indicatorRect);
	}

	SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
	SDL_RenderDebugText(renderer, 440, 50, "Brain Breaker!");

	if (checkWin()) {
		SDL_RenderDebugText(renderer, 460, 70, "Game won!");
		SDL_RenderDebugText(renderer, 450, 90, "Press R to restart!");
	}

	SDL_RenderPresent(renderer);

	return SDL_APP_CONTINUE;
}
