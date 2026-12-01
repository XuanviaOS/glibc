int
__riscv_flush_icache (void *start, void *end, unsigned long int flags)
{
  asm volatile (".option push\n\t"
                ".option arch, +zifencei\n\t"
                "fence.i\n\t"
                ".option pop" ::: "memory");
  return 0;
}
