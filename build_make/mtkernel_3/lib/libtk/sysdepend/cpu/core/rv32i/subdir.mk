################################################################################
# micro T-Kernel 3.00.07  makefile — lib/libtk/sysdepend/cpu/core/rv32i
################################################################################

OBJS += \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32i/int_rv32i.o \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32i/wusec_rv32i.o

C_DEPS += \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32i/int_rv32i.d \
./mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32i/wusec_rv32i.d


mtkernel_3/lib/libtk/sysdepend/cpu/core/rv32i/%.o: ../lib/libtk/sysdepend/cpu/core/rv32i/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
