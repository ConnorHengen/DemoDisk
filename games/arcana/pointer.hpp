// Pointer coordinates are converted to the launcher's 640 x 360 canvas.
int dragging = -1;
float pointerX = 0, pointerY = 0;
bool pointer(SDL_Event &event, Input &input) {
  bool move = event.type == SDL_EVENT_MOUSE_MOTION,
       down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
  bool up = event.type == SDL_EVENT_MOUSE_BUTTON_UP;
  if (table == Closed || table == Summary)
    return false;
  if (event.type == SDL_EVENT_MOUSE_WHEEL) {
    if (table == Editor)
      cursor = (cursor + 78 + (event.wheel.y < 0 ? 12 : -12)) % 78;
    return true;
  }
  if (!move && !down && !up)
    return false;
  float x = pointerX = move ? event.motion.x : event.button.x;
  float y = pointerY = move ? event.motion.y : event.button.y;
  if (timer || reviewLog || inspectDeck) {
    dragging = -1;
    return true;
  }
  if (table == Editor) {
    int col = int((x - 21) / 74), row = int((y - 69) / 89);
    int index = cursor / 12 * 12 + row * 6 + col;
    if (x >= 21 && col < 6 && y >= 69 && row < 2 && index < 78) {
      cursor = index;
      if (down) {
        if (event.button.button == SDL_BUTTON_RIGHT)
          input.a = true;
        else
          input.x = true;
      }
    } else if (down) {
      if (y < 58)
        input.action = true;
      else if (y > 293) {
        if (x > 505)
          input.b = true;
        else if (x > 380)
          input.use = true;
      } else if (x > 450 && y < 76)
        opponent = (opponent + 1) % 5;
    }
    return true;
  }
  if (human.field.empty())
    return true;
  if (up && dragging >= 0) {
    if (dragging < int(human.grip.size()) && y > 35 && y < 282) {
      cursor = dragging;
      input.a = true;
    }
    dragging = -1;
    return true;
  }
  if (dragging >= 0)
    return true;
  if (y >= 219 && y < 282) {
    int n = int(human.grip.size());
    float left = 320 - n * 28;
    if (x >= left && x < left + n * 56) {
      cursor = int((x - left) / 56);
      if (down && event.button.button == SDL_BUTTON_LEFT)
        dragging = cursor;
    }
  } else if (down) {
    if (y > 299 && y < 329) {
      if (x < 155)
        input.a = true;
      else if (x < 263)
        input.action = true;
      else if (x < 348)
        input.use = true;
      else if (x < 434)
        input.b = true;
      else
        input.x = true;
    } else if (x < 64 && y >= 89) {
      int index = 1 + int((y - 89) / 39);
      if (index < int(human.field.size()))
        focus = index;
    } else if (x < 240)
      focus = 0;
    else if (x < 370 && y < 130)
      input.use = true;
  }
  return true;
}
