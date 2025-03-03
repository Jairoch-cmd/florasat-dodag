#
# OMNeT++/OMNEST Makefile for $(LIB_PREFIX)florasat
#
# This file was generated with the command:
#  opp_makemake --make-so -f --deep -o florasat -O out -KINET4_3_PROJ=../../inet4.3 -DINET_IMPORT -I/usr/include/x86_64-linux-gnu/curl -I. -I$$\(INET4_3_PROJ\)/src -L/usr/local/opt/openssl/lib -L/home/juanfraire/git/leosatellites -L$$\(INET4_3_PROJ\)/src -lcrypto -lINET$$\(D\)
#

# Name of target to be created (-o option)
TARGET_DIR = .
TARGET_NAME = $(LIB_PREFIX)florasat$(D)
TARGET = $(TARGET_NAME)$(SHARED_LIB_SUFFIX)
TARGET_IMPLIB = $(TARGET_NAME)$(IMPLIB_SUFFIX)
TARGET_IMPDEF = $(TARGET_NAME)$(IMPDEF_SUFFIX)
TARGET_FILES = $(TARGET_DIR)/$(TARGET)

# C++ include paths (with -I)
INCLUDE_PATH = -I/usr/include/x86_64-linux-gnu/curl -I. -I$(INET4_3_PROJ)/src

# Additional object and library files to link with
EXTRA_OBJS =

# Additional libraries (-L, -l options)
LIBS = $(LDFLAG_LIBPATH)/usr/local/opt/openssl/lib $(LDFLAG_LIBPATH)/home/juanfraire/git/leosatellites $(LDFLAG_LIBPATH)$(INET4_3_PROJ)/src  -lcrypto -lINET$(D)

# Output directory
PROJECT_OUTPUT_DIR = ../out
PROJECTRELATIVE_PATH = src
O = $(PROJECT_OUTPUT_DIR)/$(CONFIGNAME)/$(PROJECTRELATIVE_PATH)

# Object files for local .cc, .msg and .sm files
OBJS = \
    $O/LoRa/LoRaGWRadio.o \
    $O/LoRa/LoRaRadio.o \
    $O/LoRa/MacBase.o \
    $O/LoRa/DQ/DQNodeMac.o \
    $O/LoRa/DQ/DQSatelliteMac.o \
    $O/LoRa/KiWanMac/KiWanNodeMac.o \
    $O/LoRa/KiWanMac/KiWanSatelliteMac.o \
    $O/LoRa/LoRaMac/LoRaGWMac.o \
    $O/LoRa/LoRaMac/LoRaMac.o \
    $O/LoRa/RESSIoT/RESSIoTNodeMac.o \
    $O/LoRa/RESSIoT/RESSIoTSatelliteMac.o \
    $O/LoRaApp/SimpleLoRaApp.o \
    $O/LoRaEnergyModules/LoRaEnergyConsumer.o \
    $O/LoRaPhy/LoRaAnalogModel.o \
    $O/LoRaPhy/LoRaBandListening.o \
    $O/LoRaPhy/LoRaHataOkumura.o \
    $O/LoRaPhy/LoRaLogNormalShadowing.o \
    $O/LoRaPhy/LoRaMedium.o \
    $O/LoRaPhy/LoRaMediumCache.o \
    $O/LoRaPhy/LoRaModulation.o \
    $O/LoRaPhy/LoRaNeighborCache.o \
    $O/LoRaPhy/LoRaPathLossOulu.o \
    $O/LoRaPhy/LoRaReceiver.o \
    $O/LoRaPhy/LoRaReception.o \
    $O/LoRaPhy/LoRaTransmission.o \
    $O/LoRaPhy/LoRaTransmitter.o \
    $O/constellation/ConstellationCreator.o \
    $O/core/FloraSignals.o \
    $O/core/ISLDirection.o \
    $O/core/ISLState.o \
    $O/core/PositionAwareBase.o \
    $O/core/Utils.o \
    $O/core/WalkerType.o \
    $O/events/EventManager.o \
    $O/ground/DtnGroundStationRouting.o \
    $O/ground/DtnPacketGenerator.o \
    $O/ground/GroundForwarder.o \
    $O/ground/GroundStationRoutingBase.o \
    $O/ground/LoRaNetworkServerApp.o \
    $O/ground/PacketGenerator.o \
    $O/ground/PacketGeneratorBase.o \
    $O/libnorad/ccoord.o \
    $O/libnorad/cEcef.o \
    $O/libnorad/cEci.o \
    $O/libnorad/cJulian.o \
    $O/libnorad/cNoradBase.o \
    $O/libnorad/cNoradBaseA.o \
    $O/libnorad/cNoradSDP4.o \
    $O/libnorad/cNoradSGP4.o \
    $O/libnorad/cNoradSGP4A.o \
    $O/libnorad/cOrbit.o \
    $O/libnorad/cOrbitA.o \
    $O/libnorad/cSite.o \
    $O/libnorad/cTLE.o \
    $O/libnorad/cVector.o \
    $O/libnorad/globals.o \
    $O/mobility/GroundStationMobility.o \
    $O/mobility/INorad.o \
    $O/mobility/NoradA.o \
    $O/mobility/NoradTLE.o \
    $O/mobility/SatelliteMobility.o \
    $O/mobility/SatMobility.o \
    $O/mobility/SatMobilityOrchestrator.o \
    $O/mobility/UniformGroundMobility.o \
    $O/networklayer/ConstellationRoutingTable.o \
    $O/networklayer/Ipv4Interceptor.o \
    $O/physicallayer/propagation/DtSIoTPropagation.o \
    $O/physicallayer/unitdisk/SatelliteUnitDiskTransmission.o \
    $O/physicallayer/unitdisk/SatelliteUnitDiskTransmitter.o \
    $O/routing/ForwardingTable.o \
    $O/routing/GroundForwardingTable.o \
    $O/routing/RoutingBase.o \
    $O/routing/RoutingBaseGs.o \
    $O/routing/core/DijkstraShortestPath.o \
    $O/routing/core/MinHopCount.o \
    $O/routing/ddra/DDRARouting.o \
    $O/routing/ddra/DDRARoutingGs.o \
    $O/routing/ddra/FailedLink.o \
    $O/routing/directed/DirectedRouting.o \
    $O/routing/disco/DiscoRouting.o \
    $O/routing/disco/DiscoRoutingGs.o \
    $O/routing/dspr/DSPRRouting.o \
    $O/routing/dtn/RoutingCgrModelRev17.o \
    $O/routing/dtn/RoutingDeterministic.o \
    $O/routing/dtn/SdrModel.o \
    $O/routing/dtn/SdrStatus.o \
    $O/routing/dtn/contactplan/Contact.o \
    $O/routing/dtn/contactplan/ContactPlan.o \
    $O/routing/dtn/utils/Subject.o \
    $O/routing/random/RandomRouting.o \
    $O/routing/random/RandomRoutingGs.o \
    $O/satellite/ISLAckingMac.o \
    $O/satellite/ISLInterface.o \
    $O/satellite/PacketHandler.o \
    $O/satellite/PacketHandlerRouting.o \
    $O/satellite/PacketHandlerWired.o \
    $O/satellite/SatelliteRouting.o \
    $O/satellite/SatelliteRoutingBase.o \
    $O/satellite/packetprocessing/TagBasedPacketDelayer.o \
    $O/statistics/PacketRecorder.o \
    $O/topologycontrol/ConstellationTopologyControl.o \
    $O/topologycontrol/ContactPlanTopologyControl.o \
    $O/topologycontrol/DtnTopologyControl.o \
    $O/topologycontrol/TopologyControlBase.o \
    $O/traffic/DtnTrafficGenerator.o \
    $O/traffic/UdpTrafficGenerator.o \
    $O/LoRa/LoRaMacControlInfo_m.o \
    $O/LoRa/LoRaTagInfo_m.o \
    $O/LoRa/MacFrameBase_m.o \
    $O/LoRa/DQ/DQFrame_m.o \
    $O/LoRa/KiWanMac/KiWanFrame_m.o \
    $O/LoRa/LoRaMac/LoRaMacFrame_m.o \
    $O/LoRa/RESSIoT/RESSIoTFrame_m.o \
    $O/LoRaApp/LoRaAppPacket_m.o \
    $O/LoRaPhy/LoRaPhyPreamble_m.o \
    $O/LoRaPhy/LoRaRadioControlInfo_m.o \
    $O/core/ISLDirection_m.o \
    $O/ground/DtnTransportHeader_m.o \
    $O/ground/TransportHeader_m.o \
    $O/routing/CstRoutingTag_m.o \
    $O/routing/DtnRoutingHeader_m.o \
    $O/routing/ReceivedOnTag_m.o \
    $O/routing/RoutingHeader_m.o \
    $O/routing/SendOnTag_m.o \
    $O/routing/ddra/DDRARoutingHeader_m.o \
    $O/routing/directed/DirectedRoutingHeader_m.o \
    $O/routing/disco/DiscoHeader_m.o \
    $O/routing/dspr/DSPRRoutingHeader_m.o \
    $O/satellite/DropPacketTag_m.o \
    $O/satellite/ProcessPacketTag_m.o \
    $O/satellite/QueueInsertionTimeTag_m.o \
    $O/satellite/SatSendTag_m.o \
    $O/satellite/SendAtTag_m.o \
    $O/satellite/packetprocessing/DelayPacketTag_m.o

# Message files
MSGFILES = \
    LoRa/LoRaMacControlInfo.msg \
    LoRa/LoRaTagInfo.msg \
    LoRa/MacFrameBase.msg \
    LoRa/DQ/DQFrame.msg \
    LoRa/KiWanMac/KiWanFrame.msg \
    LoRa/LoRaMac/LoRaMacFrame.msg \
    LoRa/RESSIoT/RESSIoTFrame.msg \
    LoRaApp/LoRaAppPacket.msg \
    LoRaPhy/LoRaPhyPreamble.msg \
    LoRaPhy/LoRaRadioControlInfo.msg \
    core/ISLDirection.msg \
    ground/DtnTransportHeader.msg \
    ground/TransportHeader.msg \
    routing/CstRoutingTag.msg \
    routing/DtnRoutingHeader.msg \
    routing/ReceivedOnTag.msg \
    routing/RoutingHeader.msg \
    routing/SendOnTag.msg \
    routing/ddra/DDRARoutingHeader.msg \
    routing/directed/DirectedRoutingHeader.msg \
    routing/disco/DiscoHeader.msg \
    routing/dspr/DSPRRoutingHeader.msg \
    satellite/DropPacketTag.msg \
    satellite/ProcessPacketTag.msg \
    satellite/QueueInsertionTimeTag.msg \
    satellite/SatSendTag.msg \
    satellite/SendAtTag.msg \
    satellite/packetprocessing/DelayPacketTag.msg

# SM files
SMFILES =

# Other makefile variables (-K)
INET4_3_PROJ=../../inet4.3

#------------------------------------------------------------------------------

# Pull in OMNeT++ configuration (Makefile.inc)

ifneq ("$(OMNETPP_CONFIGFILE)","")
CONFIGFILE = $(OMNETPP_CONFIGFILE)
else
CONFIGFILE = $(shell opp_configfilepath)
endif

ifeq ("$(wildcard $(CONFIGFILE))","")
$(error Config file '$(CONFIGFILE)' does not exist -- add the OMNeT++ bin directory to the path so that opp_configfilepath can be found, or set the OMNETPP_CONFIGFILE variable to point to Makefile.inc)
endif

include $(CONFIGFILE)

# Simulation kernel and user interface libraries
OMNETPP_LIBS = -loppenvir$D $(KERNEL_LIBS) $(SYS_LIBS)
ifneq ($(PLATFORM),win32)
LIBS += -Wl,-rpath,$(abspath /usr/local/opt/openssl/lib) -Wl,-rpath,$(abspath /home/juanfraire/git/leosatellites) -Wl,-rpath,$(abspath $(INET4_3_PROJ)/src)
endif

COPTS = $(CFLAGS) $(IMPORT_DEFINES) -DINET_IMPORT $(INCLUDE_PATH) -I$(OMNETPP_INCL_DIR)
MSGCOPTS = $(INCLUDE_PATH)
SMCOPTS =

# we want to recompile everything if COPTS changes,
# so we store COPTS into $COPTS_FILE (if COPTS has changed since last build)
# and make the object files depend on it
COPTS_FILE = $O/.last-copts
ifneq ("$(COPTS)","$(shell cat $(COPTS_FILE) 2>/dev/null || echo '')")
  $(shell $(MKPATH) "$O")
  $(file >$(COPTS_FILE),$(COPTS))
endif

# On Windows, the target has additional file(s). An import lib and an optional debug symbol file is created too.
ifeq ($(PLATFORM),win32)
  TARGET_FILES+= $(TARGET_DIR)/$(TARGET_IMPLIB)
  LDFLAGS+= $(LDFLAG_IMPLIB)$O/$(TARGET_IMPLIB)
  ifeq ($(TOOLCHAIN_NAME),clang-msabi)
    ifeq ($(MODE),debug)
      TARGET_FILES+=$(TARGET_DIR)/$(TARGET_NAME).pdb
    endif
  else
    TARGET_FILES+= $(TARGET_DIR)/$(TARGET_IMPDEF)
    LDFLAGS+= $(LDFLAG_IMPDEF)$O/$(TARGET_IMPDEF)
  endif
endif

#------------------------------------------------------------------------------
# User-supplied makefile fragment(s)
-include makefrag

#------------------------------------------------------------------------------

# Main target
all: $(TARGET_FILES)

$(TARGET_DIR)/% :: $O/%
	@mkdir -p $(TARGET_DIR)
	$(Q)$(LN) $< $@
ifeq ($(TOOLCHAIN_NAME),clang-msabi)
	-$(Q)-$(LN) $(<:%.dll=%.lib) $(@:%.dll=%.lib) 2>/dev/null

$O/$(TARGET_NAME).pdb: $O/$(TARGET)
endif

$O/$(TARGET) $O/$(TARGET_IMPDEF) $O/$(TARGET_IMPLIB) &: $(OBJS)  $(wildcard $(EXTRA_OBJS)) Makefile $(CONFIGFILE)
	@$(MKPATH) $O
	@echo Creating shared library: $@
	$(Q)$(SHLIB_LD) -o $O/$(TARGET) $(OBJS) $(EXTRA_OBJS) $(AS_NEEDED_OFF) $(WHOLE_ARCHIVE_ON) $(LIBS) $(WHOLE_ARCHIVE_OFF) $(OMNETPP_LIBS) $(LDFLAGS)
	$(Q)$(SHLIB_POSTPROCESS) $O/$(TARGET)
ifeq ($(PLATFORM),win32)
	$(Q)llvm-ar d $O/$(TARGET_IMPLIB) $(TARGET) # WORKAROUND: throw away the first file from the archive to make the LLD generated import lib valid
endif

.PHONY: all clean cleanall depend msgheaders smheaders

# disabling all implicit rules
.SUFFIXES :
.PRECIOUS : %_m.h %_m.cc

$O/%.o: %.cc $(COPTS_FILE) | msgheaders smheaders
	@$(MKPATH) $(dir $@)
	$(qecho) "$<"
	$(Q)$(CXX) -c $(CXXFLAGS) $(COPTS) -o $@ $<

%_m.cc %_m.h: %.msg
	$(qecho) MSGC: $<
	$(Q)$(MSGC) -s _m.cc -MD -MP -MF $O/$(basename $<)_m.h.d $(MSGCOPTS) $?

%_sm.cc %_sm.h: %.sm
	$(qecho) SMC: $<
	$(Q)$(SMC) -c++ -suffix cc $(SMCOPTS) $?

msgheaders: $(MSGFILES:.msg=_m.h)

smheaders: $(SMFILES:.sm=_sm.h)

clean:
	$(qecho) Cleaning $(TARGET)
	$(Q)-rm -rf $O
	$(Q)-rm -f $(TARGET_FILES)
	$(Q)-rm -f $(call opp_rwildcard, . , *_m.cc *_m.h *_sm.cc *_sm.h)

cleanall:
	$(Q)$(CLEANALL_COMMAND)
	$(Q)-rm -rf $(PROJECT_OUTPUT_DIR)

help:
	@echo "$$HELP_SYNOPSYS"
	@echo "$$HELP_TARGETS"
	@echo "$$HELP_VARIABLES"
	@echo "$$HELP_EXAMPLES"

# include all dependencies
-include $(OBJS:%=%.d) $(MSGFILES:%.msg=$O/%_m.h.d)
