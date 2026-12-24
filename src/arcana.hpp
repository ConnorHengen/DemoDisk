#pragma once
SDL_Texture *sheets[3];
struct Arcana : Run {
  enum Phase { Packs, Draft, Duel } phase = Packs;
  struct Card {
    int id, deck, rarity;
  };
  struct Creature {
    int life = 54, guard = 0, strength = 3, venom = 0;
  };
  Creature hero, cpu;
  vector<Card> hand, deck, pile, offer;
  mt19937 rng{random_device{}()};
  int pick = 0, theme = 0, opened = 0, stage = 0, energy = 3, draws = 1,
      companion = 0;
  float flash = 0, deal = 0;
  string report = "OPEN A PACK TO BEGIN";
  static string title(int n) {
    static const string major[] = {
        "FOOL",       "MAGICIAN", "PRIESTESS",  "EMPRESS",  "EMPEROR",
        "HIEROPHANT", "LOVERS",   "CHARIOT",    "STRENGTH", "HERMIT",
        "FORTUNE",    "JUSTICE",  "HANGED MAN", "DEATH",    "TEMPERANCE",
        "DEVIL",      "TOWER",    "STAR",       "MOON",     "SUN",
        "JUDGEMENT",  "WORLD"};
    static const string suit[] = {"WANDS", "CUPS", "SWORDS", "COINS"};
    static const string face[] = {"ACE",  "2",      "3",     "4",   "5",
                                  "6",    "7",      "8",     "9",   "10",
                                  "PAGE", "KNIGHT", "QUEEN", "KING"};
    if (n < 22)
      return major[n];
    return face[(n - 22) % 14] + " " + suit[(n - 22) / 14];
  }
  static string effect(Card c) {
    static string effects[] = {"HEAL",   "WARD",  "GROW",
                               "STRIKE", "DRAIN", "POISON"};
    return effects[c.id % 6] + " " + num(power(c));
  }
  static int power(Card c) { return 2 + c.id % 5 + c.rarity * 2; }
  static Color themeColor(int t) {
    Color colors[] = {0x5c226e, 0x104956, 0x852633};
    return colors[t];
  }
  static SDL_Texture *atlasFor(int theme) {
    static SDL_Texture *atlases[3] = {};
    if (atlases[theme])
      return atlases[theme];
    auto tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888,
                                 SDL_TEXTUREACCESS_TARGET, 13 * 96, 6 * 140);
    if (!tex)
      return nullptr;
    auto previous = SDL_GetRenderTarget(r);
    SDL_SetRenderTarget(r, tex);
    for (int i = 0; i < 78; i++) {
      int x = i % 13 * 96, y = i / 13 * 140;
      box(x, y, 96, 140, gold);
      box(x + 2, y + 2, 92, 136, themeColor(theme));
      static const int cells[] = {
          0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
          16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 0,  1,
          6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 22, 23, 18, 19,
          20, 21, 0,  1,  3,  6,  9,  10, 11, 13, 15, 18, 20, 21, 24, 25,
          4,  5,  8,  12, 16, 19, 22, 23, 27, 29, 31, 32, 34, 35};
      int sheet = i < 30 ? 0 : i < 50 ? 1 : 2;
      auto art = sheets[sheet];
      float w = art->w / 6.f, h = art->h / (sheet ? 6.f : 5.f);
      int cell = cells[i];
      SDL_FRect source{w * (cell % 6) + 1, h * (cell / 6) + 1, w - 2, h - 2},
          dst{x + 6.f, y + 21.f, 84, 84};
      SDL_SetTextureColorMod(art, theme == 1 ? 150 : 255,
                             theme == 2 ? 172 : 255, theme == 0 ? 255 : 198);
      SDL_RenderTexture(r, art, &source, &dst);
      label(title(i), x + 48, y + 7, 1.1, gold);
      for (int j = 0; j < 1 + i / 6; j++) {
        float a = j * 6.283f / (1 + i / 6);
        oval(x + 48 + 35 * cos(a), y + 63 + 35 * sin(a), 2, 2, white);
      }
      label((i % 6 < 3 ? "+ " : "- ") + num(i + 1), x + 48, y + 112, 1.3);
    }
    SDL_SetRenderTarget(r, previous);
    return atlases[theme] = tex;
  }
  Card randomCard(int t) {
    int roll = rng() % 100;
    return {int(rng() % 78), t, roll < 9 ? 2 : roll < 34 ? 1 : 0};
  }
  void open() {
    offer.clear();
    for (int i = 0; i < 5; i++)
      offer.push_back(randomCard(theme));
    offer.back().rarity = max(1, offer.back().rarity);
    phase = Draft;
    pick = 0;
    deal = 0;
    fx(36);
  }
  void draw() {
    if (pile.empty()) {
      pile = deck;
      shuffle(pile.begin(), pile.end(), rng);
    }
    hand.push_back(pile.back());
    pile.pop_back();
  }
  void battle() {
    phase = Duel;
    hero = {};
    cpu = {};
    cpu.life += stage * 9;
    cpu.strength += stage;
    hand.clear();
    pile.clear();
    for (int i = 0; i < 5; i++)
      draw();
    energy = 3;
    draws = 1;
    pick = 0;
    deal = 0;
    report = "A PLAY   X DRAW   B END TURN";
  }
  static void damage(Creature &target, int n) {
    int blocked = min(n, target.guard);
    target.guard -= blocked;
    target.life -= n - blocked;
  }
  static void apply(Card c, Creature &self, Creature &other) {
    int v = power(c);
    switch (c.id % 6) {
    case 0:
      self.life = min(75, self.life + v);
      break;
    case 1:
      self.guard += v + 2;
      break;
    case 2:
      self.strength += 1 + v / 4;
      break;
    case 3:
      damage(other, 2 * v);
      break;
    case 4:
      damage(other, v);
      self.life = min(75, self.life + v / 2);
      break;
    case 5:
      other.venom += 1 + v / 3;
      break;
    }
  }
  void tick(Input k) {
    flash = max(0.f, flash - .01667f);
    deal += .01667;
    if (phase == Packs) {
      theme = (theme + 3 + k.step) % 3;
      if (k.x)
        companion = (companion + 1) % 4;
      if (k.a)
        open();
      return;
    }
    auto &cards = phase == Draft ? offer : hand;
    int n = cards.size();
    pick = (pick + n + k.step) % n;
    if (phase == Draft) {
      if (k.a) {
        deck.push_back(offer[pick]);
        offer.erase(offer.begin() + pick);
        fx(37);
        pick = 0;
        if (offer.size() == 2) {
          if (++opened >= 3)
            battle();
          else
            phase = Packs;
        }
      }
      return;
    }
    if (k.x && draws) {
      draw();
      draws--;
      fx(36);
    }
    if (k.a) {
      Card c = hand[pick];
      apply(c, hero, cpu);
      report = effect(c);
      hand.erase(hand.begin() + pick);
      pick = 0;
      energy--;
      fx(37);
      flash = .4;
    }
    if ((k.b || !energy) && cpu.life > 0) {
      damage(cpu, hero.strength + cpu.venom);
      if (cpu.life > 0) {
        Card enemy = randomCard(stage % 3);
        apply(enemy, cpu, hero);
        report = "RIVAL  " + effect(enemy);
        damage(hero, cpu.strength + hero.venom);
      }
      while (hand.size() < 5)
        draw();
      energy = 3;
      draws = 1;
      pick = 0;
      deal = 0;
    }
    if (hero.life <= 0)
      result = -1;
    else if (cpu.life <= 0) {
      if (++stage == 3)
        result = 1;
      else {
        opened = 2;
        phase = Packs;
        fx(4);
      }
    }
  }
  void show(Card c, float x, float y, float scale, bool selected) {
    float w = 96 * scale, h = 140 * scale;
    Color edge = c.rarity == 2 ? cyan : c.rarity ? gold : white;
    box(x - w / 2 - 3, y - 3, w + 6, h + 6, selected ? white : edge);
    SDL_FRect src{float(c.id % 13 * 96), float(c.id / 13 * 140), 96, 140},
        dst{x - w / 2, y, w, h};
    SDL_RenderTexture(r, atlasFor(c.deck), &src, &dst);
    if (c.rarity == 2)
      for (int i = 0; i < 9; i++)
        box(x - w / 2, y + fmod(clockTime * 80 + i * 2, h), w, 2,
            i % 2 ? cyan : gold, 85);
    box(x - w / 2, y + h - 20, w, 20, ink);
    label(effect(c), x, y + h - 15, 1.15, edge);
  }
  void creature(int i, int row, float x, float y, float size) {
    float w = clay->w / 4.f, h = clay->h / 2.f;
    SDL_FRect src{w * i + 2, h * row + 2, w - 4, h - 4},
        dst{x - size / 2, y - size, size, size};
    SDL_RenderTexture(r, clay, &src, &dst);
  }
  void paint() {
    sky(0x110c26, themeColor(theme));
    string names[] = {"VESPER", "TIDAL", "EMBER"};
    if (phase == Packs) {
      label("ARCANA   /   CHOOSE A PACK", 320, 39, 2.1, gold);
      for (int i = 0; i < 3; i++) {
        float x = 145 + 175 * i, y = i == theme ? 81 : 100;
        box(x - 67, y, 134, 157, i == theme ? gold : ink);
        box(x - 64, y + 3, 128, 151, themeColor(i));
        creature(i, 0, x, y + 121, 119);
        label(names[i], x, y + 128, 1.7);
      }
      creature(companion, 0, 103, 326, 68);
      label("X  FAMILIAR    A OPEN   " + num(opened) + " / 3", 338, 278, 1.55,
            gold);
      label("DECK " + num(deck.size()) + "    CHOOSE THREE CARDS PER PACK", 338,
            306, 1.3);
      return;
    }
    if (phase == Draft) {
      label(names[theme] + "    /    PICK " + num(int(offer.size()) - 2) +
                " MORE",
            320, 54, 2.3, gold);
      label("REGULAR     SPECIAL     HOLO", 320, 97, 1.5);
    } else {
      creature(companion, 1, 158, 173, 139);
      creature((companion + stage + 1) % 4, 0,
               480 + flash * sin(clockTime * 90) * 12, 166, 124);
      for (int i = 0; i < 2; i++) {
        auto c = i ? cpu : hero;
        int x = i ? 553 : 81;
        box(x - 66, 33, 132, 42, ink, 216);
        label((i ? "CPU " : "YOU ") + num(c.life), x, 38, 1.5, gold);
        label("ATK " + num(c.strength) + "  DEF " + num(c.guard), x, 59, 1.17);
      }
      label("DUEL " + num(stage + 1) + "/3", 320, 46, 1.8, gold);
      label("POWER " + num(energy), 320, 86);
      label(report, 320, 121, 1.18, cyan);
    }
    auto &cards = phase == Draft ? offer : hand;
    for (int i = 0; i < int(cards.size()); i++) {
      float x = 320 + (i - (cards.size() - 1) * .5f) * 104,
            y = (phase == Draft ? 151 : 184) - (i == pick ? 18 : 0) +
                max(0.f, 1 - deal * 5 + i * .14f) * 190;
      show(cards[i], x, y, phase == Draft ? 1.f : .86f, i == pick);
    }
    Card c = cards[pick];
    string rarity[] = {"REGULAR", "SPECIAL", "HOLO"};
    label(rarity[c.rarity] + "   /   " + title(c.id) +
              (c.id % 6 < 3 ? "   SELF" : "   ENEMY"),
          320, 314, 1.35, gold);
  }
};
