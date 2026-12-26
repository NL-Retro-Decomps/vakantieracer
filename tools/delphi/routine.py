"""Follow the code of one Delphi routine from its first byte to its last."""
import re

import capstone

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def walk(image, start, limit):
    """(end, instructions, tables, calls) of the routine at `start`, which ends before `limit`.

    What makes Delphi's routines different:
      try       pushes the address of its handler. For `finally` that is a jump to Delphi's own handler and
                a jump back; the rest of the routine follows, though nothing seems to lead to it
      except    a list of classes and their handlers lies between the instructions
      case      a list of addresses lies behind the jump, sometimes with a list of bytes before it
    `tables` has those lists as (address, end); `calls` the routines outside that it calls or jumps to."""
    at = reach = start
    instructions, tables, calls = [], [], set()
    handlers, leave = set(), None
    while at < limit:
        ins = next(MD.disasm(image.bytes(at, 16), at), None)
        if ins is None:
            return None
        after = at + ins.size
        instructions.append(ins)
        target = int(ins.op_str, 16) if re.fullmatch(r'0x[0-9a-f]+', ins.op_str) else None
        jump = None
        if ins.mnemonic == 'push' and at + 1 in image.pointers:
            if re.match(rb'\x64\xff[\x30-\x37]', image.bytes(after, 3)):
                jump = target
                handlers.add(target)
        elif ins.mnemonic == 'call' and target is not None:
            calls.add(target)
        elif ins.mnemonic[0] == 'j' and target is not None:
            jump = target
            if not start <= target < limit:
                calls.add(target)
        if jump is not None and start <= jump < limit:
            reach = max(reach, jump)
        at = after
        if ins.mnemonic == 'jmp' and ins.address in handlers:
            leave = at
            reach = max(reach, at)  # what follows is the way back, or the code behind `except`
        elif ins.mnemonic == 'jmp' and ins.address == leave:
            reach = max(reach, at)  # behind the handler of a `finally` the routine goes on
        if ins.mnemonic == 'jmp':
            begin = at
            if target is None and (m := re.search(r'\*4 \+ (0x[0-9a-f]+)\]', ins.op_str)):
                table = int(m[1], 16)
                if at <= table < limit:
                    at = table
                    while at in image.pointers and start <= image.pointers[at] < limit:
                        reach = max(reach, image.pointers[at])
                        at += 4
            elif 0 < image.dword(at) < 64 and at + 8 in image.pointers and at < image.pointers[at + 8] < limit:
                count = image.dword(at)
                at += 4
                for _ in range(count):
                    reach = max(reach, image.pointers.get(at + 4, 0))
                    at += 8
            if at > begin:
                tables.append((begin, at))
        # The main program ends with a call that does not return, and its string constants follow.
        halt = start == image.entry and ins.mnemonic == 'call' and image.dword((at + 3) // 4 * 4) == 0xffffffff
        if (ins.mnemonic in ('ret', 'jmp') or halt) and at > reach:
            return at, instructions, tables, calls
    return None
