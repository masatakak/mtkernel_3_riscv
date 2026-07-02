################################################################################
# micro T-Kernel 3.00  makefile
################################################################################

OBJS += \
./mtkernel_3/lib/libtk/sysdepend/cpu/riscv_virt/int_riscv_virt.o

C_DEPS += \
./mtkernel_3/lib/libtk/sysdepend/cpu/riscv_virt/int_riscv_virt.d

mtkernel_3/lib/libtk/sysdepend/cpu/riscv_virt/%.o: ../lib/libtk/sysdepend/cpu/riscv_virt/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
