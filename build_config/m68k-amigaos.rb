# Cross compiling configuration for classic AmigaOS 3.x (m68k)
#
# Requires the m68k-amigaos-gcc toolchain (bebbo / AmigaPorts).
# Set AMIGA_GCC to its install prefix (default: ~/opt/amiga-gcc).
#
#   rake MRUBY_CONFIG=build_config/m68k-amigaos.rb
#
# Output: build/m68k-amigaos/bin/{mruby,mirb,mrbc}

MRuby::Build.new do |conf|
  # native build, needed for mrbc and to run the build itself
  conf.toolchain :gcc
  conf.gembox 'default'
end

MRuby::CrossBuild.new('m68k-amigaos' + (ENV['AMIGA_BUILD_SUFFIX'] || '')) do |conf|
  toolchain :gcc
  conf.ports :amiga, :posix

  prefix = ENV['AMIGA_GCC'] || File.expand_path('~/opt/amiga-gcc')
  bin    = File.join(prefix, 'bin')
  cpu    = ENV['AMIGA_CPU'] || '-m68020'

  conf.cc do |cc|
    cc.command = File.join(bin, 'm68k-amigaos-gcc')
    cc.flags = [cpu, '-noixemul', *(ENV['AMIGA_OPT'] || '-Os -fomit-frame-pointer').split]
    cc.defines << 'MRB_NO_IO_PREAD_PWRITE'
  end

  conf.linker do |linker|
    linker.command = File.join(bin, 'm68k-amigaos-gcc')
    linker.flags = [cpu, '-noixemul', *(ENV['AMIGA_LDFLAGS'] || '').split]
    linker.libraries = %w(m)
  end

  conf.archiver do |archiver|
    archiver.command = File.join(bin, 'm68k-amigaos-ar')
  end

  conf.gembox 'stdlib'
  conf.gembox 'stdlib-ext'
  conf.gembox 'math'
  conf.gembox 'metaprog'

  conf.gem core: 'mruby-io'
  conf.gem core: 'mruby-errno'
  conf.gem core: 'mruby-dir'
  conf.gem core: 'mruby-time'
  conf.gem core: 'mruby-sleep'
  conf.gem core: 'mruby-exit'

  # AmigaOS startup glue: 256 KB stack, C locale (see amiga/mruby-amiga-startup)
  conf.gem File.expand_path('../amiga/mruby-amiga-startup', __dir__)
  # system, backticks, IO.popen and ENV (see amiga/mruby-amiga-system)
  conf.gem File.expand_path('../amiga/mruby-amiga-system', __dir__)
  # raw keys, window size and screen output for text UIs (see amiga/mruby-amiga-console)
  conf.gem File.expand_path('../amiga/mruby-amiga-console', __dir__)

  conf.gem core: 'mruby-bin-mrbc'
  conf.gem core: 'mruby-bin-mirb'
  conf.gem core: 'mruby-bin-mruby'

  # `rake test` runs mrbtest under vamos (pip install amitools machine68k)
  conf.enable_test
  conf.test_runner do |t|
    t.command = ENV['VAMOS'] || 'vamos'
    t.flags = ['-C', cpu == '-m68000' ? '68000' : '68020', *%w[-m 8192 -s 512 -q --]]
  end
end
