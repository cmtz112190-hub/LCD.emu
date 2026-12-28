// Made by gendb.py: the instructions of the class HMCS40 in the Windows LCD.emu (after MAME's hmcs40, BSD-3-Clause, hap). Part of struct Hmcs40 in chips.h.
  // ---- dispatch: mirrors MAME hmcs40.cpp execute_run() switch hierarchy ----
  void dispatch(int op) {
    // Top-level: match on (op & 0x3F0)
    int top = op & 0x3F0;
    switch (top) {
      case 0x1C0: case 0x1D0: case 0x1E0: case 0x1F0: op_br();    return;
      case 0x3C0: case 0x3D0: case 0x3E0: case 0x3F0: op_cal();   return;
      case 0x340: case 0x350: op_lpu();   return;
      case 0x010: op_lmiiy(); return;
      case 0x070: op_lai();   return;
      case 0x080: op_ai();    return;
      case 0x0F0: op_xamr();  return;
      case 0x140: op_lxi();   return;
      case 0x150: op_lyi();   return;
      case 0x160: op_lbi();   return;
      case 0x170: op_lti();   return;
      case 0x210: op_mnei();  return;
      case 0x270: op_alei();  return;
      case 0x280: op_ynei();  return;
    }
    // Mid-level: match on (op & 0x3FC) — 2-bit parameter
    int mid = op & 0x3FC;
    switch (mid) {
      case 0x0C0: case 0x0C4: op_lar();  return;
      case 0x0E0: case 0x0E4: op_lbr();  return;
      case 0x2C0: case 0x2C4: op_lra();  return;
      case 0x2E0: case 0x2E4: op_lrb();  return;
      case 0x360: case 0x364: op_tbr();  return;
      case 0x368: case 0x36C: op_p();    return;
      case 0x000: op_xsp();  return;
      case 0x004: op_sem();  return;
      case 0x008: op_lam();  return;
      case 0x020: op_lbm();  return;
      case 0x0D0: op_sedd(); return;
      case 0x200: op_tm();   return;
      case 0x204: op_rem();  return;
      case 0x208: op_xma();  return;
      case 0x220: op_xmb();  return;
      case 0x2D0: op_redd(); return;
    }
    // Exact opcode match
    switch (op) {
      case 0x024: op_blem();  return;
      case 0x030: op_amc();   return;
      case 0x034: op_am();    return;
      case 0x03C: op_lta();   return;
      case 0x040: op_lxa();   return;
      case 0x045: op_das();   return;
      case 0x046: op_daa();   return;
      case 0x04C: op_rec();   return;
      case 0x04F: op_sec();   return;
      case 0x050: op_lya();   return;
      case 0x054: op_iy();    return;
      case 0x058: op_ayy();   return;
      case 0x060: op_lba();   return;
      case 0x064: op_ib();    return;
      case 0x090: op_sed();   return;
      case 0x094: op_td();    return;
      case 0x0A0: op_seif1(); return;
      case 0x0A1: op_secf();  return;
      case 0x0A2: op_seif0(); return;
      case 0x0A4: op_seie();  return;
      case 0x0A5: op_setf();  return;
      case 0x110: case 0x111: op_lmaiy(); return;
      case 0x114: case 0x115: op_lmady(); return;
      case 0x118: op_lay();   return;
      case 0x120: op_or();    return;
      case 0x124: op_anem();  return;
      case 0x1A0: op_tif1();  return;
      case 0x1A1: op_ti1();   return;
      case 0x1A2: op_tif0();  return;
      case 0x1A3: op_ti0();   return;
      case 0x1A5: op_ttf();   return;
      case 0x224: op_rotr();  return;
      case 0x225: op_rotl();  return;
      case 0x230: op_smc();   return;
      case 0x234: op_alem();  return;
      case 0x23C: op_lat();   return;
      case 0x240: op_laspx(); return;
      case 0x244: op_nega();  return;
      case 0x24F: op_tc();    return;
      case 0x250: op_laspy(); return;
      case 0x254: op_dy();    return;
      case 0x258: op_syy();   return;
      case 0x260: op_lab();   return;
      case 0x267: op_db();    return;
      case 0x290: op_red();   return;
      case 0x2A0: op_reif1(); return;
      case 0x2A1: op_recf();  return;
      case 0x2A2: op_reif0(); return;
      case 0x2A4: op_reie();  return;
      case 0x2A5: op_retf();  return;
      case 0x320: op_comb();  return;
      case 0x324: op_bnem();  return;
      case 0x3A4: op_rtni();  return;
      case 0x3A7: op_rtn();   return;
    }
  }

  // ---- opcodes ----
  // Register moves
  void op_lab()   { a = b; }
  void op_lba()   { b = a; }
  void op_lay()   { a = y; }
  void op_laspx() { a = spx; }
  void op_laspy() { a = spy; }
  void op_xamr() {
    // Exchange A with Memory Register (MR). HMCS44/45/46/47 put all MRs on last file ($F0).
    int addr = op & 0xF;
    addr |= 0xF0;
    addr &= datamask;
    int old = a;
    a = ram[ramAddr(addr)] & 0xF;
    ram[ramAddr(addr)] = old & 0xF;   // (through the mirror, as in MAME)
  }

  // RAM pointers
  void op_lxa()  { x = a; }
  void op_lya()  { y = a; }
  void op_lxi()  { x = i; }
  void op_lyi()  { y = i; }
  void op_iy()   { y = (y + 1) & 0xF; s = (y != 0) ? 1 : 0; }
  void op_dy()   { y = (y - 1) & 0xF; s = (y != 0xF) ? 1 : 0; }
  void op_ayy()  { int t = y + a; s = (t >> 4) & 1; y = t & 0xF; }
  void op_syy()  { int t = y - a; s = ((~t) >> 4) & 1; y = t & 0xF; }
  void op_xsp()  {
    if (op & 1) { int t = x; x = spx; spx = t; }
    if (op & 2) { int t = y; y = spy; spy = t; }
  }

  // RAM move
  void op_lam()   { a = ram_r(); op_xsp(); }
  void op_lbm()   { b = ram_r(); op_xsp(); }
  void op_xma()   { int o = a; a = ram_r(); ram_w(o); op_xsp(); }
  void op_xmb()   { int o = b; b = ram_r(); ram_w(o); op_xsp(); }
  void op_lmaiy() { ram_w(a); op_iy(); op_xsp(); }
  void op_lmady() { ram_w(a); op_dy(); op_xsp(); }

  // Immediates
  void op_lmiiy() { ram_w(i); op_iy(); }
  void op_lai()   { a = i; }
  void op_lbi()   { b = i; }

  // Arithmetic
  void op_ai()   { int t = a + i; s = (t >> 4) & 1; a = t & 0xF; }
  void op_ib()   { b = (b + 1) & 0xF; s = (b != 0) ? 1 : 0; }
  void op_db()   { b = (b - 1) & 0xF; s = (b != 0xF) ? 1 : 0; }
  void op_amc()  { int t = a + ram_r() + c; c = (t >> 4) & 1; s = c; a = t & 0xF; }
  void op_smc()  { int t = (ram_r() - a - (c ^ 1)); c = ((~t) >> 4) & 1; s = c; a = t & 0xF; }
  void op_am()   { int t = a + ram_r(); s = (t >> 4) & 1; a = t & 0xF; }
  void op_daa()  { if (c || a > 9) { a = (a + 6) & 0xF; c = 1; } }
  void op_das()  { if (!c || a > 9) { a = (a + 10) & 0xF; c = 0; } }
  void op_nega() { a = (0 - a) & 0xF; }
  void op_comb() { b ^= 0xF; }
  void op_sec()  { c = 1; }
  void op_rec()  { c = 0; }
  void op_tc()   { s = c; }
  void op_rotl() { a = (a << 1) | c; c = (a >> 4) & 1; a &= 0xF; }
  void op_rotr() { int c = a & 1; a = (a >> 1) | (c << 3); c = c; }
  void op_or()   { a |= b; }

  // Compares
  void op_mnei() { s = (i != ram_r()) ? 1 : 0; }
  void op_ynei() { s = (y != i) ? 1 : 0; }
  void op_anem() { s = (a != ram_r()) ? 1 : 0; }
  void op_bnem() { s = (b != ram_r()) ? 1 : 0; }
  void op_alei() { s = (a <= i) ? 1 : 0; }
  void op_alem() { s = (a <= ram_r()) ? 1 : 0; }
  void op_blem() { s = (b <= ram_r()) ? 1 : 0; }

  // RAM bit manipulation
  void op_sem()  { ram_w(ram_r() |  (1 << (op & 3))); }
  void op_rem()  { ram_w(ram_r() & ~(1 << (op & 3))); }
  void op_tm()   { s = (ram_r() >> (op & 3)) & 1; }

  // Branch / control flow
  void op_br()   {
    if (s) pc = (pc & ~0x3F) | (op & 0x3F);
    else s = 1;
  }
  void op_cal()  {
    if (s) { block_int = true; pushStack(); pc = op & 0x3F; }
    else s = 1;
  }
  void op_lpu()  {
    if (s) { block_int = true; pc_upper = op & 0x1F; }
    else op |= 0x400; // mark unhandled so deferred-apply doesn't fire
  }
  void op_tbr()  {
    int address = a | (b << 4) | (c << 8) | ((op & 7) << 9) | (pc & ~0x3F);
    pc = address & pcmask;
  }
  void op_rtn()  { popStack(); }

  // Interrupts
  void op_seie()  { ie = 1; }
  void op_seif0() { if0 = 1; }
  void op_seif1() { if1 = 1; }
  void op_setf()  { tf = 1; }
  void op_secf()  { cf = 1; }
  void op_reie()  { ie = 0; }
  void op_reif0() { if0 = 0; }
  void op_reif1() { if1 = 0; }
  void op_retf()  { tf = 0; }
  void op_recf()  { cf = 0; }
  void op_ti0()   { s = int0; }
  void op_ti1()   { s = int1; }
  void op_tif0()  { s = if0; }
  void op_tif1()  { s = if1; }
  void op_ttf()   { s = tf; }
  void op_lti()   { tc = i; prescaler = 0; }
  void op_lta()   { tc = a; prescaler = 0; }
  void op_lat()   { a = tc; }
  void op_rtni()  { op_seie(); op_rtn(); }

  // I/O
  void op_sed()   { writeD(y, 1); }
  void op_red()   { writeD(y, 0); }
  void op_td()    { s = readDPin(y); }
  void op_sedd()  { writeD(op & 3, 1); }
  void op_redd()  { writeD(op & 3, 0); }
  void op_lar()   { a = readRPort(op & 7); }
  void op_lbr()   { b = readRPort(op & 7); }
  void op_lra()   { writeR(op & 7, a); }
  void op_lrb()   { writeR(op & 7, b); }
  void op_p() {
    // Pattern generation: fetch a 10-bit word from ROM using A:B:C plus (op&7)
    cycle();
    int address = (a | (b << 4) | (c << 8) | ((op & 7) << 9) | (pc & ~0x3F)) & prgmask;
    int data = prg[address] & 0x3FF;
    // Data layout (MAME): if bit 8 set, write bitswap into A:B. If bit 9 set, write bitswap into R2:R3.
    if (data & 0x100) {
      // B3 B2 B1 B0 A0 A1 A2 A3 — so A = bitrev(low nibble), B = high nibble of low byte
      int low = data & 0xFF;
      a = ((low & 1) << 3) | ((low & 2) << 1) | ((low & 4) >> 1) | ((low & 8) >> 3);
      b = (low >> 4) & 0xF;
    }
    if (data & 0x200) {
      // R20 R21 R22 R23 R30 R31 R32 R33 — reverse full byte then split
      int low = data & 0xFF;
      int rev = 0;
      for (int i = 0; i < 8; i++) if (low & (1 << i)) rev |= 1 << (7 - i);
      writeR(2, rev & 0xF);
      writeR(3, (rev >> 4) & 0xF);
    }
  }
