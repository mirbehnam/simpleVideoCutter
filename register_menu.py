import winreg
import os
import ctypes

exe = os.path.abspath(r'dist\SimpleVideoCutter.exe')

# 1. Register Application for 'Open with' (باز کردن با...)
app_path = r'Software\Classes\Applications\SimpleVideoCutter.exe'
app_key = winreg.CreateKey(winreg.HKEY_CURRENT_USER, app_path)
winreg.SetValueEx(app_key, 'FriendlyAppName', 0, winreg.REG_SZ, 'Video Cutter')

cmd_key = winreg.CreateKey(winreg.HKEY_CURRENT_USER, app_path + r'\shell\open\command')
winreg.SetValue(cmd_key, '', winreg.REG_SZ, f'"{exe}" "%1"')

supp_key = winreg.CreateKey(winreg.HKEY_CURRENT_USER, app_path + r'\SupportedTypes')
video_exts = ['.mp4', '.mkv', '.mov', '.avi', '.webm', '.ts', '.m4v', '.flv', '.wmv']
for ext in video_exts:
    winreg.SetValueEx(supp_key, ext, 0, winreg.REG_SZ, '')

# 2. Add to OpenWithList and OpenWithProgids for each video extension
for ext in video_exts:
    winreg.CreateKey(winreg.HKEY_CURRENT_USER, f'Software\\Classes\\{ext}\\OpenWithList\\SimpleVideoCutter.exe')
    owp_key = winreg.CreateKey(winreg.HKEY_CURRENT_USER, f'Software\\Classes\\{ext}\\OpenWithProgids')
    winreg.SetValueEx(owp_key, 'SimpleVideoCutter.Video', 0, winreg.REG_SZ, '')

# 3. Register ProgID
prog_key = winreg.CreateKey(winreg.HKEY_CURRENT_USER, r'Software\Classes\SimpleVideoCutter.Video')
winreg.SetValue(prog_key, '', winreg.REG_SZ, 'Video File')
prog_cmd = winreg.CreateKey(winreg.HKEY_CURRENT_USER, r'Software\Classes\SimpleVideoCutter.Video\shell\open\command')
winreg.SetValue(prog_cmd, '', winreg.REG_SZ, f'"{exe}" "%1"')

# 4. Context Menu: 'Open with Video Cutter'
targets = [
    r'Software\Classes\SystemFileAssociations\video\shell\VideoCutter',
    r'Software\Classes\SystemFileAssociations\.mp4\shell\VideoCutter',
    r'Software\Classes\*\shell\VideoCutter'
]

for t in targets:
    k = winreg.CreateKey(winreg.HKEY_CURRENT_USER, t)
    winreg.SetValue(k, '', winreg.REG_SZ, 'Open with Video Cutter')
    winreg.SetValueEx(k, 'Icon', 0, winreg.REG_SZ, f'"{exe}",0')
    ck = winreg.CreateKey(winreg.HKEY_CURRENT_USER, t + r'\command')
    winreg.SetValue(ck, '', winreg.REG_SZ, f'"{exe}" "%1"')

# 5. Tell Windows Shell that file associations have changed!
SHCNE_ASSOCCHANGED = 0x08000000
SHCNF_IDLIST = 0x0000
ctypes.windll.shell32.SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, None, None)

print('SUCCESS: Registered in Open With menu and context menu!')
