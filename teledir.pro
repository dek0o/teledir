TEMPLATE = subdirs
CONFIG += ordered


exists(console/console.pro):  SUBDIRS += console/console.pro
exists(gui/gui.pro):          SUBDIRS += gui/gui.pro
