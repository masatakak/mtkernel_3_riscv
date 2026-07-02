################################################################################
# micro T-Kernel 3.00  makefile
################################################################################

OBJS += \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/int_rv32.o \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/wusec_rv32.o

C_DEPS += \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/int_rv32.d \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/wusec_rv32.d

mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32/%.o: ../lib/libtk/sysdepend/cpu/core/rv32/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
