# nVRAM_tray
Windows10/11のタスクトレイにVRAM使用率を表示するだけの軽量アプリ。(NVIDA GPU専用)
  
<img width="580" height="122" alt="task_tray" src="https://github.com/user-attachments/assets/d72c7fb4-08b7-491d-9bc6-4c2785df9e17" />

    
# 概要
* 現在のVRAM使用量率をタスクトレイに表示します。１秒更新です。
* NvAPIを使用しているので、nVidiaのGPUでしか使用できません(※)。  
　そのかわり、動作がとても軽くリソース消費量も小さいです。  

  
# 使い方
* nVRAM_tray.exeを実行します。(64bit環境専用)
* " VC***.DLLが不足している "という趣旨のメッセージが出て起動しない場合は  
  下記のMicrosoft公式ページからランタイムライブラリをダウンロードしてインストールしましょう。  
   短縮リンク: https://aka.ms/vc14/vc_redist.x64.exe  

  
# 終了方法
* トレイアイコンを右クリックして[EXIT]を実行します。  
  アイコンが無い場合はタスクマネージャーからnVRAM_trayを探して終了させます。  

  
# トレイアイコンが隠れてしまう場合
* Windows11では一般アプリのアイコンは自動的に隠されてしまいますが、以下の手順で隠れないように出来ます。

* [Win]+[R]キーを押し、下記のコマンドを実行する。  
  explorer shell:::{05d7b0f4-2121-4eff-bf6b-ed3f69b894d9}
  
  <img width="360" height="197" alt="win_r_shell" src="https://github.com/user-attachments/assets/3e007106-0161-47da-a9d9-1e6212916520" />
  　  
    
* [通知領域アイコン]の設定が出現します。  
  [nVRAM_tray.exe]を[アイコンと通知を表示]に設定しましょう。  
  
  <img width="658" height="264" alt="trayicon_settings" src="https://github.com/user-attachments/assets/23cf77a6-59f2-4a93-8481-341b46428c4e" />
  　  

  
