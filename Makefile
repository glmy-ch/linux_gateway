cc := gcc

.PHONY: mqt_test app_mqtt_test app_device_test ota_http_test ota_version_test gateway_test
app_test := APP/app_mqtt.c APP/app_mqtt.h
log := thirdparty/log.c thirdparty/log.h
app_device := APP/app_device.c APP/app_device.h
app_device_mqt := APP/device/app_device_mqt.c APP/device/app_device_mqt.h
json := thirdparty/cJSON.c thirdparty/cJSON.h
mqt_test : test/mqt_test.c
	-$(cc) $^ -o $@ -lpaho-mqtt3c
	-./$@
	-rm $@

app_mqtt_test : test/app_mqtt_test.c $(app_test) $(log) 
	$(cc) $^ -o $@ -lpaho-mqtt3c -IAPP -Ithirdparty
	./$@
	rm -f $@

include := -Ithirdparty -IAPP -I/usr/include/modbus
lib := -lpaho-mqtt3c -lmodbus -lpthread

device_obj := APP/app_device.c APP/app_device.h \
              APP/app_buff.c APP/app_buff.h \
              APP/app_modbus.c APP/app_modbus.h \
              APP/app_mqtt.c APP/app_mqtt.h \
              APP/app_pthread.c APP/app_pthread.h \
              APP/app_message.c APP/app_message.h \
              APP/app_common.c APP/app_common.h \
              $(log) $(json)

app_device_test : test/test_device.c $(device_obj)
	$(cc) $^ -o $@ $(include) $(lib)
	./$@
	rm -f $@



ota_http:= ota/app_ota.c ota/app_ota.h
ota_http_test: test/ota_test.c $(ota_http) $(log)
	$(cc) $^ -o $@ -Iota -Ithirdparty -lcurl
	./$@
	rm -f $@

ota_version:= ota/ota_version.c ota/ota_version.h
ota_version_test: test/ota_version_test.c $(ota_version) $(json) $(ota_http) $(log)
	$(cc) $^ -o $@ -Iota -Ithirdparty -lcurl -lcrypto
	./$@
	rm -f $@

gateway_obj := $(device_obj) $(ota_version) $(ota_http) \
               APP/app_runner.c APP/app_runner.h \
               daemon/daemon_runner.c daemon/daemon_runner.h \
               daemon/daemon_sub_process.c daemon/daemon_sub_process.h

gateway_test: test/gateway_test.c $(gateway_obj)
	$(cc) $^ -o $@ -IAPP -Iota -Idaemon -Ithirdparty -I/usr/include/modbus -lpaho-mqtt3c -lmodbus -lpthread -lcurl -lcrypto
	./$@ version
	rm -f $@


