#include "cpu.hpp"
#include "mmu.hpp"
#include "interrupts.hpp"

void CPU::initialize() {
    reg.af = 0x01B0;
    reg.bc = 0x0013;
    reg.de = 0x00D8;
    reg.hl = 0x014D;
    reg.sp = 0xFFFE;
    reg.pc = 0x0100;
    ime     = false;
    halted  = false;
    stopped = false;
}

uint8_t CPU::fetchByte(MMU& mmu) {
    return mmu.read(reg.pc++);
}

uint16_t CPU::fetchWord(MMU& mmu) {
    uint16_t lo = fetchByte(mmu);
    uint16_t hi = fetchByte(mmu);
    return (hi << 8) | lo;
}

void CPU::push(uint16_t val, MMU& mmu) {
    mmu.write(--reg.sp, val >> 8);
    mmu.write(--reg.sp, val & 0xFF);
}

uint16_t CPU::pop(MMU& mmu) {
    uint16_t lo = mmu.read(reg.sp++);
    uint16_t hi = mmu.read(reg.sp++);
    return (hi << 8) | lo;
}

int CPU::step(MMU& mmu) {
    handleInterrupts(mmu);
    if (halted) return 4;

    uint8_t opcode = fetchByte(mmu);
    return executeOpcode(opcode, mmu);
}

void CPU::handleInterrupts(MMU& mmu) {
    uint8_t pending = mmu.ie & mmu.ifl & 0x1F;
    if (!pending) return;

    if (halted) halted = false;
    if (!ime)   return;

    ime = false;
    for (int i = 0; i < 5; ++i) {
        if (pending & (1 << i)) {
            mmu.ifl &= ~(1 << i);
            push(reg.pc, mmu);
            reg.pc = 0x0040 + (i * 8);
            break;
        }
    }
}

int CPU::executeOpcode(uint8_t opcode, MMU& mmu) {
    // ---- ALU helpers ----
    auto add8 = [&](uint8_t v) {
        uint16_t r = reg.a + v;
        setFlag(FLAG_H, ((reg.a & 0xF) + (v & 0xF)) > 0xF);
        setFlag(FLAG_C, r > 0xFF);
        reg.a = uint8_t(r);
        setFlag(FLAG_Z, reg.a == 0);
        setFlag(FLAG_N, false);
    };
    auto adc8 = [&](uint8_t v) {
        uint8_t cy = getFlag(FLAG_C) ? 1 : 0;
        uint16_t r = reg.a + v + cy;
        setFlag(FLAG_H, ((reg.a & 0xF) + (v & 0xF) + cy) > 0xF);
        setFlag(FLAG_C, r > 0xFF);
        reg.a = uint8_t(r);
        setFlag(FLAG_Z, reg.a == 0);
        setFlag(FLAG_N, false);
    };
    auto sub8 = [&](uint8_t v) {
        setFlag(FLAG_H, (reg.a & 0xF) < (v & 0xF));
        setFlag(FLAG_C, reg.a < v);
        reg.a -= v;
        setFlag(FLAG_Z, reg.a == 0);
        setFlag(FLAG_N, true);
    };
    auto sbc8 = [&](uint8_t v) {
        uint8_t cy = getFlag(FLAG_C) ? 1 : 0;
        uint16_t t = (uint16_t)reg.a - v - cy;
        setFlag(FLAG_H, (reg.a & 0xF) < (v & 0xF) + cy);
        setFlag(FLAG_C, reg.a < (uint16_t)v + cy);
        reg.a = uint8_t(t);
        setFlag(FLAG_Z, reg.a == 0);
        setFlag(FLAG_N, true);
    };
    auto and8 = [&](uint8_t v) { reg.a &= v; setFlag(FLAG_Z,!reg.a); setFlag(FLAG_N,0); setFlag(FLAG_H,1); setFlag(FLAG_C,0); };
    auto xor8 = [&](uint8_t v) { reg.a ^= v; setFlag(FLAG_Z,!reg.a); setFlag(FLAG_N,0); setFlag(FLAG_H,0); setFlag(FLAG_C,0); };
    auto or8  = [&](uint8_t v) { reg.a |= v; setFlag(FLAG_Z,!reg.a); setFlag(FLAG_N,0); setFlag(FLAG_H,0); setFlag(FLAG_C,0); };
    auto cp8  = [&](uint8_t v) {
        setFlag(FLAG_H, (reg.a & 0xF) < (v & 0xF));
        setFlag(FLAG_C, reg.a < v);
        setFlag(FLAG_Z, reg.a == v);
        setFlag(FLAG_N, true);
    };
    auto inc8 = [&](uint8_t v) -> uint8_t {
        setFlag(FLAG_H, (v & 0xF) == 0xF);
        v++;
        setFlag(FLAG_Z, v == 0);
        setFlag(FLAG_N, false);
        return v;
    };
    auto dec8 = [&](uint8_t v) -> uint8_t {
        setFlag(FLAG_H, (v & 0xF) == 0);
        v--;
        setFlag(FLAG_Z, v == 0);
        setFlag(FLAG_N, true);
        return v;
    };
    auto addHL = [&](uint16_t v) {
        uint32_t r = reg.hl + v;
        setFlag(FLAG_H, ((reg.hl & 0xFFF) + (v & 0xFFF)) > 0xFFF);
        setFlag(FLAG_C, r > 0xFFFF);
        reg.hl = uint16_t(r);
        setFlag(FLAG_N, false);
    };
    // Register index: B=0 C=1 D=2 E=3 H=4 L=5 (HL)=6 A=7
    auto getR = [&](uint8_t r) -> uint8_t {
        switch (r & 7) {
            case 0: return reg.b; case 1: return reg.c;
            case 2: return reg.d; case 3: return reg.e;
            case 4: return reg.h; case 5: return reg.l;
            case 6: return mmu.read(reg.hl);
            case 7: return reg.a;
        }
        return 0;
    };
    auto setR = [&](uint8_t r, uint8_t v) {
        switch (r & 7) {
            case 0: reg.b=v; break; case 1: reg.c=v; break;
            case 2: reg.d=v; break; case 3: reg.e=v; break;
            case 4: reg.h=v; break; case 5: reg.l=v; break;
            case 6: mmu.write(reg.hl, v); break;
            case 7: reg.a=v; break;
        }
    };

    // 0x40-0x7F: LD r,r block
    if (opcode >= 0x40 && opcode <= 0x7F) {
        if (opcode == 0x76) { halted = true; return 4; }
        uint8_t dst = (opcode >> 3) & 7;
        uint8_t src = opcode & 7;
        setR(dst, getR(src));
        return (dst == 6 || src == 6) ? 8 : 4;
    }
    // 0x80-0xBF: ALU r block
    if (opcode >= 0x80 && opcode <= 0xBF) {
        uint8_t op = (opcode >> 3) & 7;
        uint8_t v  = getR(opcode & 7);
        int cyc = ((opcode & 7) == 6) ? 8 : 4;
        switch (op) {
            case 0: add8(v); break; case 1: adc8(v); break;
            case 2: sub8(v); break; case 3: sbc8(v); break;
            case 4: and8(v); break; case 5: xor8(v); break;
            case 6: or8(v);  break; case 7: cp8(v);  break;
        }
        return cyc;
    }

    switch (opcode) {
    // ---- Misc ----
    case 0x00: return 4;  // NOP
    case 0x10: fetchByte(mmu); stopped = true; return 4; // STOP

    // ---- 16-bit loads ----
    case 0x01: reg.bc = fetchWord(mmu); return 12;
    case 0x11: reg.de = fetchWord(mmu); return 12;
    case 0x21: reg.hl = fetchWord(mmu); return 12;
    case 0x31: reg.sp = fetchWord(mmu); return 12;
    case 0x08: { uint16_t a = fetchWord(mmu); mmu.write16(a, reg.sp); return 20; }

    // ---- LD (rr),A / LD A,(rr) ----
    case 0x02: mmu.write(reg.bc, reg.a); return 8;
    case 0x0A: reg.a = mmu.read(reg.bc); return 8;
    case 0x12: mmu.write(reg.de, reg.a); return 8;
    case 0x1A: reg.a = mmu.read(reg.de); return 8;
    case 0x22: mmu.write(reg.hl++, reg.a); return 8;
    case 0x2A: reg.a = mmu.read(reg.hl++); return 8;
    case 0x32: mmu.write(reg.hl--, reg.a); return 8;
    case 0x3A: reg.a = mmu.read(reg.hl--); return 8;

    // ---- INC/DEC 16-bit ----
    case 0x03: reg.bc++; return 8;
    case 0x13: reg.de++; return 8;
    case 0x23: reg.hl++; return 8;
    case 0x33: reg.sp++; return 8;
    case 0x0B: reg.bc--; return 8;
    case 0x1B: reg.de--; return 8;
    case 0x2B: reg.hl--; return 8;
    case 0x3B: reg.sp--; return 8;

    // ---- INC 8-bit ----
    case 0x04: reg.b = inc8(reg.b); return 4;
    case 0x0C: reg.c = inc8(reg.c); return 4;
    case 0x14: reg.d = inc8(reg.d); return 4;
    case 0x1C: reg.e = inc8(reg.e); return 4;
    case 0x24: reg.h = inc8(reg.h); return 4;
    case 0x2C: reg.l = inc8(reg.l); return 4;
    case 0x34: { uint8_t v = mmu.read(reg.hl); mmu.write(reg.hl, inc8(v)); return 12; }
    case 0x3C: reg.a = inc8(reg.a); return 4;

    // ---- DEC 8-bit ----
    case 0x05: reg.b = dec8(reg.b); return 4;
    case 0x0D: reg.c = dec8(reg.c); return 4;
    case 0x15: reg.d = dec8(reg.d); return 4;
    case 0x1D: reg.e = dec8(reg.e); return 4;
    case 0x25: reg.h = dec8(reg.h); return 4;
    case 0x2D: reg.l = dec8(reg.l); return 4;
    case 0x35: { uint8_t v = mmu.read(reg.hl); mmu.write(reg.hl, dec8(v)); return 12; }
    case 0x3D: reg.a = dec8(reg.a); return 4;

    // ---- LD r,n ----
    case 0x06: reg.b = fetchByte(mmu); return 8;
    case 0x0E: reg.c = fetchByte(mmu); return 8;
    case 0x16: reg.d = fetchByte(mmu); return 8;
    case 0x1E: reg.e = fetchByte(mmu); return 8;
    case 0x26: reg.h = fetchByte(mmu); return 8;
    case 0x2E: reg.l = fetchByte(mmu); return 8;
    case 0x36: mmu.write(reg.hl, fetchByte(mmu)); return 12;
    case 0x3E: reg.a = fetchByte(mmu); return 8;

    // ---- Accumulator rotates ----
    case 0x07: { uint8_t c=reg.a>>7; reg.a=(reg.a<<1)|c; setFlag(FLAG_C,c); setFlag(FLAG_Z,0); setFlag(FLAG_N,0); setFlag(FLAG_H,0); return 4; } // RLCA
    case 0x0F: { uint8_t c=reg.a&1;  reg.a=(reg.a>>1)|(c<<7); setFlag(FLAG_C,c); setFlag(FLAG_Z,0); setFlag(FLAG_N,0); setFlag(FLAG_H,0); return 4; } // RRCA
    case 0x17: { uint8_t c=reg.a>>7; reg.a=(reg.a<<1)|(getFlag(FLAG_C)?1:0); setFlag(FLAG_C,c); setFlag(FLAG_Z,0); setFlag(FLAG_N,0); setFlag(FLAG_H,0); return 4; } // RLA
    case 0x1F: { uint8_t c=reg.a&1;  reg.a=(reg.a>>1)|((getFlag(FLAG_C)?1:0)<<7); setFlag(FLAG_C,c); setFlag(FLAG_Z,0); setFlag(FLAG_N,0); setFlag(FLAG_H,0); return 4; } // RRA

    // ---- ADD HL,rr ----
    case 0x09: addHL(reg.bc); return 8;
    case 0x19: addHL(reg.de); return 8;
    case 0x29: addHL(reg.hl); return 8;
    case 0x39: addHL(reg.sp); return 8;

    // ---- JR ----
    case 0x18: { int8_t e=(int8_t)fetchByte(mmu); reg.pc+=e; return 12; }
    case 0x20: { int8_t e=(int8_t)fetchByte(mmu); if(!getFlag(FLAG_Z)){reg.pc+=e; return 12;} return 8; }
    case 0x28: { int8_t e=(int8_t)fetchByte(mmu); if( getFlag(FLAG_Z)){reg.pc+=e; return 12;} return 8; }
    case 0x30: { int8_t e=(int8_t)fetchByte(mmu); if(!getFlag(FLAG_C)){reg.pc+=e; return 12;} return 8; }
    case 0x38: { int8_t e=(int8_t)fetchByte(mmu); if( getFlag(FLAG_C)){reg.pc+=e; return 12;} return 8; }

    // ---- DAA / CPL / SCF / CCF ----
    case 0x27: {
        if (!getFlag(FLAG_N)) {
            if (getFlag(FLAG_C) || reg.a > 0x99) { reg.a += 0x60; setFlag(FLAG_C, true); }
            if (getFlag(FLAG_H) || (reg.a & 0xF) > 0x9) reg.a += 0x06;
        } else {
            if (getFlag(FLAG_C)) reg.a -= 0x60;
            if (getFlag(FLAG_H)) reg.a -= 0x06;
        }
        setFlag(FLAG_Z, reg.a == 0);
        setFlag(FLAG_H, false);
        return 4;
    }
    case 0x2F: reg.a=~reg.a; setFlag(FLAG_N,1); setFlag(FLAG_H,1); return 4; // CPL
    case 0x37: setFlag(FLAG_N,0); setFlag(FLAG_H,0); setFlag(FLAG_C,1); return 4; // SCF
    case 0x3F: setFlag(FLAG_N,0); setFlag(FLAG_H,0); setFlag(FLAG_C,!getFlag(FLAG_C)); return 4; // CCF

    // ---- PUSH / POP ----
    case 0xC5: push(reg.bc, mmu); return 16;
    case 0xD5: push(reg.de, mmu); return 16;
    case 0xE5: push(reg.hl, mmu); return 16;
    case 0xF5: push(reg.af, mmu); return 16;
    case 0xC1: reg.bc = pop(mmu); return 12;
    case 0xD1: reg.de = pop(mmu); return 12;
    case 0xE1: reg.hl = pop(mmu); return 12;
    case 0xF1: reg.af = pop(mmu) & 0xFFF0; return 12; // lower nibble of F always 0

    // ---- JP ----
    case 0xC3: { uint16_t a=fetchWord(mmu); reg.pc=a; return 16; }
    case 0xE9: reg.pc=reg.hl; return 4;
    case 0xC2: { uint16_t a=fetchWord(mmu); if(!getFlag(FLAG_Z)){reg.pc=a; return 16;} return 12; }
    case 0xCA: { uint16_t a=fetchWord(mmu); if( getFlag(FLAG_Z)){reg.pc=a; return 16;} return 12; }
    case 0xD2: { uint16_t a=fetchWord(mmu); if(!getFlag(FLAG_C)){reg.pc=a; return 16;} return 12; }
    case 0xDA: { uint16_t a=fetchWord(mmu); if( getFlag(FLAG_C)){reg.pc=a; return 16;} return 12; }

    // ---- CALL ----
    case 0xCD: { uint16_t a=fetchWord(mmu); push(reg.pc,mmu); reg.pc=a; return 24; }
    case 0xC4: { uint16_t a=fetchWord(mmu); if(!getFlag(FLAG_Z)){push(reg.pc,mmu);reg.pc=a;return 24;} return 12; }
    case 0xCC: { uint16_t a=fetchWord(mmu); if( getFlag(FLAG_Z)){push(reg.pc,mmu);reg.pc=a;return 24;} return 12; }
    case 0xD4: { uint16_t a=fetchWord(mmu); if(!getFlag(FLAG_C)){push(reg.pc,mmu);reg.pc=a;return 24;} return 12; }
    case 0xDC: { uint16_t a=fetchWord(mmu); if( getFlag(FLAG_C)){push(reg.pc,mmu);reg.pc=a;return 24;} return 12; }

    // ---- RET ----
    case 0xC9: reg.pc=pop(mmu); return 16;
    case 0xD9: reg.pc=pop(mmu); ime=true; return 16; // RETI
    case 0xC0: if(!getFlag(FLAG_Z)){reg.pc=pop(mmu); return 20;} return 8;
    case 0xC8: if( getFlag(FLAG_Z)){reg.pc=pop(mmu); return 20;} return 8;
    case 0xD0: if(!getFlag(FLAG_C)){reg.pc=pop(mmu); return 20;} return 8;
    case 0xD8: if( getFlag(FLAG_C)){reg.pc=pop(mmu); return 20;} return 8;

    // ---- RST ----
    case 0xC7: push(reg.pc,mmu); reg.pc=0x00; return 16;
    case 0xCF: push(reg.pc,mmu); reg.pc=0x08; return 16;
    case 0xD7: push(reg.pc,mmu); reg.pc=0x10; return 16;
    case 0xDF: push(reg.pc,mmu); reg.pc=0x18; return 16;
    case 0xE7: push(reg.pc,mmu); reg.pc=0x20; return 16;
    case 0xEF: push(reg.pc,mmu); reg.pc=0x28; return 16;
    case 0xF7: push(reg.pc,mmu); reg.pc=0x30; return 16;
    case 0xFF: push(reg.pc,mmu); reg.pc=0x38; return 16;

    // ---- ALU immediate ----
    case 0xC6: add8(fetchByte(mmu)); return 8;
    case 0xCE: adc8(fetchByte(mmu)); return 8;
    case 0xD6: sub8(fetchByte(mmu)); return 8;
    case 0xDE: sbc8(fetchByte(mmu)); return 8;
    case 0xE6: and8(fetchByte(mmu)); return 8;
    case 0xEE: xor8(fetchByte(mmu)); return 8;
    case 0xF6: or8 (fetchByte(mmu)); return 8;
    case 0xFE: cp8 (fetchByte(mmu)); return 8;

    // ---- LDH / special memory ----
    case 0xE0: mmu.write(0xFF00+fetchByte(mmu), reg.a); return 12;
    case 0xF0: reg.a = mmu.read(0xFF00+fetchByte(mmu)); return 12;
    case 0xE2: mmu.write(0xFF00+reg.c, reg.a); return 8;
    case 0xF2: reg.a = mmu.read(0xFF00+reg.c); return 8;
    case 0xEA: { uint16_t a=fetchWord(mmu); mmu.write(a,reg.a); return 16; }
    case 0xFA: { uint16_t a=fetchWord(mmu); reg.a=mmu.read(a); return 16; }
    case 0xF9: reg.sp=reg.hl; return 8;
    case 0xF8: {
        int8_t e=(int8_t)fetchByte(mmu);
        setFlag(FLAG_Z,0); setFlag(FLAG_N,0);
        setFlag(FLAG_H, ((reg.sp & 0xF) + (uint8_t(e) & 0xF)) > 0xF);
        setFlag(FLAG_C, ((reg.sp & 0xFF) + uint8_t(e)) > 0xFF);
        reg.hl = uint16_t(reg.sp + e);
        return 12;
    }

    // ---- ADD SP,e ----
    case 0xE8: {
        int8_t e=(int8_t)fetchByte(mmu);
        setFlag(FLAG_Z,0); setFlag(FLAG_N,0);
        setFlag(FLAG_H, ((reg.sp & 0xF) + (uint8_t(e) & 0xF)) > 0xF);
        setFlag(FLAG_C, ((reg.sp & 0xFF) + uint8_t(e)) > 0xFF);
        reg.sp = uint16_t(reg.sp + e);
        return 16;
    }

    // ---- Control ----
    case 0xF3: ime=false; return 4; // DI
    case 0xFB: ime=true;  return 4; // EI
    case 0xCB: return executeCB(mmu);

    default: return 4; // illegal opcode = NOP
    }
}

int CPU::executeCB(MMU& mmu) {
    uint8_t op = fetchByte(mmu);
    uint8_t r  = op & 7;
    uint8_t b  = (op >> 3) & 7;

    auto getR = [&]() -> uint8_t {
        switch (r) {
            case 0: return reg.b; case 1: return reg.c;
            case 2: return reg.d; case 3: return reg.e;
            case 4: return reg.h; case 5: return reg.l;
            case 6: return mmu.read(reg.hl);
            case 7: return reg.a;
        }
        return 0;
    };
    auto setR = [&](uint8_t v) {
        switch (r) {
            case 0: reg.b=v; break; case 1: reg.c=v; break;
            case 2: reg.d=v; break; case 3: reg.e=v; break;
            case 4: reg.h=v; break; case 5: reg.l=v; break;
            case 6: mmu.write(reg.hl, v); break;
            case 7: reg.a=v; break;
        }
    };

    switch (op >> 6) {
    case 0: { // rotates and shifts
        uint8_t v = getR();
        switch (b) {
        case 0: { uint8_t c=v>>7; v=(v<<1)|c; setFlag(FLAG_C,c); break; }         // RLC
        case 1: { uint8_t c=v&1;  v=(v>>1)|(c<<7); setFlag(FLAG_C,c); break; }    // RRC
        case 2: { uint8_t c=v>>7; v=(v<<1)|(getFlag(FLAG_C)?1:0); setFlag(FLAG_C,c); break; } // RL
        case 3: { uint8_t c=v&1;  v=(v>>1)|((getFlag(FLAG_C)?1:0)<<7); setFlag(FLAG_C,c); break; } // RR
        case 4: { setFlag(FLAG_C,v>>7); v=(v<<1); break; }                         // SLA
        case 5: { setFlag(FLAG_C,v&1);  v=(v>>1)|(v&0x80); break; }               // SRA (arithmetic)
        case 6: { v=(v<<4)|(v>>4); setFlag(FLAG_C,false); break; }                 // SWAP
        case 7: { setFlag(FLAG_C,v&1);  v=(v>>1); break; }                         // SRL
        }
        setFlag(FLAG_Z, v==0); setFlag(FLAG_N,0); setFlag(FLAG_H,0);
        setR(v);
        return (r == 6) ? 16 : 8;
    }
    case 1: { // BIT
        setFlag(FLAG_Z, !(getR() & (1 << b)));
        setFlag(FLAG_N, false);
        setFlag(FLAG_H, true);
        return (r == 6) ? 12 : 8;
    }
    case 2: setR(getR() & ~(1 << b)); return (r == 6) ? 16 : 8; // RES
    case 3: setR(getR() |  (1 << b)); return (r == 6) ? 16 : 8; // SET
    }
    return 8;
}
