################################################################################
# micro T-Kernel 3.00.07  makefile — kernel/sysdepend/iote_swc1
################################################################################

OBJS += \
./mtkernel_3/kernel/sysdepend/iote_swc1/cpu_clock.o \
./mtkernel_3/kernel/sysdepend/iote_swc1/devinit.o \
./mtkernel_3/kernel/sysdepend/iote_swc1/hw_setting.o \
./mtkernel_3/kernel/sysdepend/iote_swc1/power_save.o

C_DEPS += \
./mtkernel_3/kernel/sysdepend/iote_swc1/cpu_clock.d \
./mtkernel_3/kernel/sysdepend/iote_swc1/devinit.d \
./mtkernel_3/kernel/sysdepend/iote_swc1/hw_setting.d \
./mtkernel_3/kernel/sysdepend/iote_swc1/power_save.d


mtkernel_3/kernel/sysdepend/iote_swc1/%.o: ../kernel/sysdepend/iote_swc1/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
