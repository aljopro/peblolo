top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    ctx.load('pebble_sdk')


def build(ctx):
    ctx.load('pebble_sdk')
    env = ctx.env
    ctx.env = ctx.all_envs['emery']
    ctx.set_group('emery')
    elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
    ctx.pbl_build(source=ctx.path.ant_glob('src/c/*.c'), target=elf, bin_type='app')
    ctx.env = env
    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=[{'platform': 'emery', 'app_elf': elf}], js=[])
