################################################################################
# micro T-Kernel 3.00.07  makefile — lib/libtm/sysdepend/iote_swc1
################################################################################

OBJS += \
./mtkernel_3/lib/libtm/sysdepend/iote_swc1/tm_com.o

C_DEPS += \
./mtkernel_3/lib/libtm/sysdepend/iote_swc1/tm_com.d


mtkernel_3/lib/libtm/sysdepend/iote_swc1/%.o: ../lib/libtm/sysdepend/iote_swc1/%.c
	@echo 'Building file: $<'
	$(GCC) $(CFLAGS) -D$(TARGET) $(INCPATH) -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '
