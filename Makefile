#ODOORS="../OpenDoors"
WWIVSRC="../wwiv/"
WWIVBUILD="../wwiv-build/"
TARGET=xw5-autosend

prototype: prototype.o Prototype.o
	g++ --std=c++17 -o prototype prototype.o Prototype.o $(WWIVBUILD)vcpkg_installed/x64-linux/lib/libfmt.a $(WWIVBUILD)bbs/libbbs_lib.a $(WWIVBUILD)sdk/libsdk.a $(WWIVBUILD)core/libcore.a

$(TARGET): main.o Program.o INIReader.o
	g++ --std=c++17 -o $(TARGET) ../inih/ini.o INIReader.o main.o Program.o $(WWIVBUILD)bbs/libbbs_lib.a $(WWIVBUILD)sdk/libsdk.a $(WWIVBUILD)core/libcore.a $(WWIVBUILD)vcpkg_installed/x64-linux/lib/libfmt.a

prototype.o: prototype.cpp
	g++ --std=c++17 -I$(WWIVSRC) -c prototype.cpp

Prototype.o: Prototype.cpp
	g++ --std=c++17 -I$(WWIVSRC) -I$(WWIVBUILD)vcpkg_installed/x64-linux/include/ -c Prototype.cpp

clean:
	rm $(TARGET) prototype Prototype.o prototype.o
