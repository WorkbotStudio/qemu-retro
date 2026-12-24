===========
QEMU-RETRO
===========

AI USAGE
=============

| While i do not use AI generated code in this fork, due to the fact that i'm using Google
| to search for documentation related to the devices this fork implements, the AI overview
| does more often than not pop up. And yes, i do sometimes check what the AI overview has
| to say.

FEATURES
=============

| - Microsoft Bus Mouse emulation (ported from 86Box's mouse_bus.c implementation):
|   Available under: "-device bus-mouse"
|   It makes the mouse work under Windows 1.0 without the need to replace mouse.drv
|   NOTE: Only the Microsoft Bus Mouse has been ported, so no InPort Bus Mouse (yet)
|
| - The Epson FX-80 Printer:
|   Available under: "-device epson-fx80"
|   Output directory can be controlled with the environment variable "PRINTER_OUTPUT_DIR"
|   NOTE: This device is still in development, this means a few things:
|   1. Limited text printing (Not every mode is supported yet, and what is supported may not be 100% accurate)
|   2. Console logs (The terminal/log file/console WILL be spammed with debug messages when using this device)
|   3. Performance (I am aware the performance isn't as good as it could be)
|   4. File size (Currently the resulting .bmp images are uncompressed, resulting in each image being ~13.1 MB)
|   5. Bugs (The device hasn't been extensively tested yet, so please don't expect 100% accurate results)
|
| - The Western Digital Paradise VGA Plus 16 (ported from 86Box's vid_paradise.c implementation):
|   Available under: "-device paradise-vga16"
|   Currently broken (only available when running ./configure with the "--enable-broken-devices" flag)
|   It allows you to install Windows 2.x with 256 color support

BROKEN DEVICES
=============

| Some devices added by this fork are marked as "Currently broken", this means that while you can load
| them, they are currently broken to the point of being practically unusable.
| These devices can only be accessed by running ./configure with the "--enable-broken-devices" flag.
| There are multiple reasons for these broken devices being included in the first place:
| 1. It gives people who want to contribute to the fork a starting point in case they just so happen
| to want to try implementing one of the broken devices.
| 2. It allows me to move on to working on different parts of the fork
| (Because as it turns out, seeing the same broken results for weeks on end gets boring after a while)
| 3. It allows me to avoid using branches (and the potential consequences of messing that up), as
| i am (relatively speaking) new to git, and thus a little afraid of messing things up.
| 4. It allows me to more regularly update the fork (keeping it up to date with upstream without fearing
| that doing so will delete the devices i'm working on)
| 5. Depending on the context (and if you find software/hardware glitches funny to begin with),
| watching these devices completely fail can be a little funny.

IMPROVEMENTS
=============

| - Modifier key support for the runtime QEMU commandline
|   NOTE: This is still in development, and currently only Ctrl is supported (though no copy/cut yet,
|   and currently any display backend other than 'gtk' or 'sdl' do not support copy/cut/paste at all)
| - Clipboard support for the SDL backend (copied from https://github.com/cmspam/winq-emu/pull/5)
|   NOTE: it was slightly modified to make it work correctly, and to make it optional just like with GTK.
|   Just like with GTK, you have to add "clipboard=on" to the "-display sdl" parameter for it to work
| - The runtime QEMU commandline autocomplete now checks if the cursor is inside a set of quotation marks

FIXED BUGS
=============

| - GTK mouse capture under wayland not restraining the mouse properly
|   This does add wayland-client, wayland-protocols and wayland-scanner as dependencies when compiling in
|   a wayland environment.
| - The runtime QEMU commandline registering shift/ctrl/alt+arrow keys as text when the GTK backend is used
| - The runtime QEMU commandline not registering modifier keys correctly when the SDL backend is used
|   NOTE: This is still in development, and currently only Ctrl works properly
| - The runtime QEMU commandline autocomplete printing "unterminated string" when used between quotation marks

DEVICE BIOS/ROM dumps
=============

Some devices added by this project may require you to provide your own BIOS/ROM dumps,
for more information, please see 'pc-bios/optional/ADDITIONAL-ROMS-GO-HERE.txt'

WARNING
=============

This is a hobby project of mine, so the development speed is... Unreliable, at best.

Please see ROADMAP.rst for future plans

Below is the original QEMU readme

===========
QEMU README
===========

QEMU is a generic and open source machine & userspace emulator and
virtualizer.

QEMU is capable of emulating a complete machine in software without any
need for hardware virtualization support. By using dynamic translation,
it achieves very good performance. QEMU can also integrate with the Xen
and KVM hypervisors to provide emulated hardware while allowing the
hypervisor to manage the CPU. With hypervisor support, QEMU can achieve
near native performance for CPUs. When QEMU emulates CPUs directly it is
capable of running operating systems made for one machine (e.g. an ARMv7
board) on a different machine (e.g. an x86_64 PC board).

QEMU is also capable of providing userspace API virtualization for Linux
and BSD kernel interfaces. This allows binaries compiled against one
architecture ABI (e.g. the Linux PPC64 ABI) to be run on a host using a
different architecture ABI (e.g. the Linux x86_64 ABI). This does not
involve any hardware emulation, simply CPU and syscall emulation.

QEMU aims to fit into a variety of use cases. It can be invoked directly
by users wishing to have full control over its behaviour and settings.
It also aims to facilitate integration into higher level management
layers, by providing a stable command line interface and monitor API.
It is commonly invoked indirectly via the libvirt library when using
open source applications such as oVirt, OpenStack and virt-manager.

QEMU as a whole is released under the GNU General Public License,
version 2. For full licensing details, consult the LICENSE file.


Documentation
=============

Documentation can be found hosted online at
`<https://www.qemu.org/documentation/>`_. The documentation for the
current development version that is available at
`<https://www.qemu.org/docs/master/>`_ is generated from the ``docs/``
folder in the source tree, and is built by `Sphinx
<https://www.sphinx-doc.org/en/master/>`_.


Building
========

QEMU is multi-platform software intended to be buildable on all modern
Linux platforms, OS-X, Win32 (via the Mingw64 toolchain) and a variety
of other UNIX targets. The simple steps to build QEMU are:


.. code-block:: shell

  mkdir build
  cd build
  ../configure
  make

Additional information can also be found online via the QEMU website:

* `<https://wiki.qemu.org/Hosts/Linux>`_
* `<https://wiki.qemu.org/Hosts/Mac>`_
* `<https://wiki.qemu.org/Hosts/W32>`_


Submitting patches
==================

The QEMU source code is maintained under the GIT version control system.

.. code-block:: shell

   git clone https://gitlab.com/qemu-project/qemu.git

When submitting patches, one common approach is to use 'git
format-patch' and/or 'git send-email' to format & send the mail to the
qemu-devel@nongnu.org mailing list. All patches submitted must contain
a 'Signed-off-by' line from the author. Patches should follow the
guidelines set out in the `style section
<https://www.qemu.org/docs/master/devel/style.html>`_ of
the Developers Guide.

Additional information on submitting patches can be found online via
the QEMU website:

* `<https://wiki.qemu.org/Contribute/SubmitAPatch>`_
* `<https://wiki.qemu.org/Contribute/TrivialPatches>`_

The QEMU website is also maintained under source control.

.. code-block:: shell

  git clone https://gitlab.com/qemu-project/qemu-web.git

* `<https://www.qemu.org/2017/02/04/the-new-qemu-website-is-up/>`_

A 'git-publish' utility was created to make above process less
cumbersome, and is highly recommended for making regular contributions,
or even just for sending consecutive patch series revisions. It also
requires a working 'git send-email' setup, and by default doesn't
automate everything, so you may want to go through the above steps
manually for once.

For installation instructions, please go to:

*  `<https://github.com/stefanha/git-publish>`_

The workflow with 'git-publish' is:

.. code-block:: shell

  $ git checkout master -b my-feature
  $ # work on new commits, add your 'Signed-off-by' lines to each
  $ git publish

Your patch series will be sent and tagged as my-feature-v1 if you need to refer
back to it in the future.

Sending v2:

.. code-block:: shell

  $ git checkout my-feature # same topic branch
  $ # making changes to the commits (using 'git rebase', for example)
  $ git publish

Your patch series will be sent with 'v2' tag in the subject and the git tip
will be tagged as my-feature-v2.

Bug reporting
=============

The QEMU project uses GitLab issues to track bugs. Bugs
found when running code built from QEMU git or upstream released sources
should be reported via:

* `<https://gitlab.com/qemu-project/qemu/-/issues>`_

If using QEMU via an operating system vendor pre-built binary package, it
is preferable to report bugs to the vendor's own bug tracker first. If
the bug is also known to affect latest upstream code, it can also be
reported via GitLab.

For additional information on bug reporting consult:

* `<https://wiki.qemu.org/Contribute/ReportABug>`_


ChangeLog
=========

For version history and release notes, please visit
`<https://wiki.qemu.org/ChangeLog/>`_ or look at the git history for
more detailed information.


Contact
=======

The QEMU community can be contacted in a number of ways, with the two
main methods being email and IRC:

* `<mailto:qemu-devel@nongnu.org>`_
* `<https://lists.nongnu.org/mailman/listinfo/qemu-devel>`_
* #qemu on irc.oftc.net

Information on additional methods of contacting the community can be
found online via the QEMU website:

* `<https://wiki.qemu.org/Contribute/StartHere>`_
