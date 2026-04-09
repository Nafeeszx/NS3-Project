# Install script for directory: /home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "default")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so" AND
     NOT IS_SYMLINK "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so")
    file(RPATH_CHECK
         FILE "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so"
         RPATH "/usr/local/lib:$ORIGIN/:$ORIGIN/../lib:/usr/local/lib64:$ORIGIN/:$ORIGIN/../lib64")
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE SHARED_LIBRARY FILES "/home/nafees/ns-allinone-3.45/ns-3.45/build/lib/libns3.45-nr-default.so")
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so" AND
     NOT IS_SYMLINK "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so")
    file(RPATH_CHANGE
         FILE "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so"
         OLD_RPATH "/home/nafees/ns-allinone-3.45/ns-3.45/build/lib::::::::::::::::::::::::::::::::::"
         NEW_RPATH "/usr/local/lib:$ORIGIN/:$ORIGIN/../lib:/usr/local/lib64:$ORIGIN/:$ORIGIN/../lib64")
    if(CMAKE_INSTALL_DO_STRIP)
      execute_process(COMMAND "/usr/bin/strip" "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libns3.45-nr-default.so")
    endif()
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/ns3" TYPE FILE FILES
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/beamforming-helper-base.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/cc-bwp-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/file-scenario-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/grid-scenario-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/hexagonal-grid-scenario-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/ideal-beamforming-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/node-distribution-scenario-interface.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-bearer-stats-calculator.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-bearer-stats-connector.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-bearer-stats-simple.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-channel-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-epc-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-mac-rx-trace.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-mac-scheduling-stats.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-no-backhaul-epc-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-phy-rx-trace.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-point-to-point-epc-helper-base.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-point-to-point-epc-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-radio-environment-map-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-spectrum-value-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/nr-stats-calculator.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/realistic-beamforming-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/scenario-parameters.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/helper/three-gpp-ftp-m1-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/bandwidth-part-gnb.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/bandwidth-part-ue.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/beam-id.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/beam-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/beamforming-vector.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/bwp-manager-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/bwp-manager-gnb.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/bwp-manager-ue.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/ideal-beamforming-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/lena-error-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-a2-a4-rsrq-handover-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-a3-rsrp-handover-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-amc.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-anr-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-anr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-as-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-asn1-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-cb-two-port.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-cb-type-one-sp.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-cb-type-one.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ccm-mac-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ccm-rrc-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ch-access-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-chunk-processor.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-common.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-component-carrier.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-control-messages.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-csi-rs-filter.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-cc-t1.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-cc-t2.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-cc.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-error-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-ir-t1.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-ir-t2.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-ir.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-t1.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eesm-t2.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-gnb-application.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-gnb-s1-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-gtpc-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-gtpu-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-mme-application.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-pgw-application.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-s11-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-s1ap-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-sgw-application.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-tft-classifier.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-tft.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-ue-nas.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-x2-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-x2-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-epc-x2.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eps-bearer-tag.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-eps-bearer.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-error-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-fh-control.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-fh-phy-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-fh-sched-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-cmac-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-component-carrier-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-cphy-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-mac.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-net-device.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-phy.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-gnb-rrc.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-handover-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-handover-management-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-harq-phy.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-initial-association.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-interference-base.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-interference.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-lte-amc.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-lte-mi-error-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-csched-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-harq-process.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-harq-vector.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-header-fs-dl.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-header-fs-ul.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-header-fs.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-header-vs-dl.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-header-vs-ul.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-header-vs.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-pdu-info.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-sched-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-cqi-management.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-harq-rr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-lc-alg.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-lc-qos.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-lc-rr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-lcg.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ns3.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma-mr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma-pf.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma-qos.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma-rr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma-symbol-per-beam.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma-random.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ofdma.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-srs-default.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-srs.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-tdma-mr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-tdma-pf.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-tdma-qos.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-tdma-rr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-tdma-random.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-tdma.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ue-info-mr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ue-info-pf.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ue-info-qos.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ue-info-rr.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler-ue-info.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-scheduler.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mac-short-bsr-ce.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mimo-chunk-processor.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mimo-matrices.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-mimo-signal.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-net-device.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-no-op-component-carrier-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-no-op-handover-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pdcp-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pdcp-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pdcp-tag.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pdcp.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-phy-mac-common.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-phy-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-phy-tag.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-phy.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pm-search-fast.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pm-search-full.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pm-search-ideal.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pm-search-sasaoka.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-pm-search.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-radio-bearer-info.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-radio-bearer-tag.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-am-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-am.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-sdu-status-tag.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-sequence-number.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-tag.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-tm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc-um.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rlc.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rrc-header.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rrc-protocol-ideal.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rrc-protocol-real.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-rrc-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-simple-ue-component-carrier-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-spectrum-phy.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-spectrum-signal-parameters.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-ccm-rrc-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-cmac-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-component-carrier-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-cphy-sap.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-mac.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-net-device.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-phy.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-power-control.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-ue-rrc.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/nr-vendor-specific-parameters.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/realistic-beamforming-algorithm.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/realistic-bf-manager.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/resource-assignment-matrix.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/model/sfnsf.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/channels/nyu/nyu-channel-condition-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/channels/nyu/nyu-channel-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/channels/nyu/nyu-propagation-loss-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/channels/nyu/nyu-spectrum-propagation-loss-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/distance-based-three-gpp-spectrum-propagation-loss-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/fast-fading-constant-position-mobility-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/nr-json.hpp"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/parse-string-to-vector.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/helper/traffic-generator-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/helper/xr-traffic-mixer-helper.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-3gpp-audio-data.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-3gpp-generic-video.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-3gpp-pose-control.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-ftp-single.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-ngmn-ftp-multi.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-ngmn-gaming.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-ngmn-video.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator-ngmn-voip.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/traffic-generators/model/traffic-generator.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/wraparound-model/hexagonal-wraparound-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/contrib/nr/utils/wraparound-three-gpp-spectrum-propagation-loss-model.h"
    "/home/nafees/ns-allinone-3.45/ns-3.45/build/include/ns3/nr-module.h"
    )
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("/home/nafees/ns-allinone-3.45/ns-3.45/cmake-cache/contrib/nr/examples/cmake_install.cmake")

endif()

