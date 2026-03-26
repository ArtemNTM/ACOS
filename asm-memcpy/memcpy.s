  .intel_syntax noprefix

  .text
  .global my_memcpy

my_memcpy:
  push rbp
  mov rbp, rsp

label:
  cmp edx, 8
  jb not_block
  mov r8, qword ptr [rsi]
  mov qword ptr [rdi], r8
  add rdi, 8
  add rsi, 8
  sub edx, 8
  jmp label
not_block:
  cmp edx, 0
  jz end
  mov r8b, byte ptr [rsi]
  mov byte ptr [rdi], r8b
  add rdi, 1
  add rsi, 1
  sub edx, 1
  jmp not_block
end:
  mov rsp, rbp
  pop rbp
  ret
