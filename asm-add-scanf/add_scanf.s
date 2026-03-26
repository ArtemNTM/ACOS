  .intel_syntax noprefix
  .text
  .global add_scanf
  .extern scanf

add_scanf:
  push rbp
  mov rbp, rsp
  sub rsp, 16

  mov rdi, offset format_string_scanf
  lea rsi, [rbp - 8]
  lea rdx, [rbp - 16]
  call scanf
  
  xor rax, rax
  add rax, [rbp - 8]
  add rax, [rbp - 16]

  mov rsp, rbp
  pop rbp
  ret

.data
format_string_scanf:
  .string "%lld%lld"
