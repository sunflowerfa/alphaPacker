#!/bin/bash
#
# OBS Alpha Packer Uninstaller
#
# Double-click this file to uninstall OBS Alpha Packer
#

# Change to script directory
cd "$(dirname "$0")"

PLUGIN_PATH="$HOME/Library/Application Support/obs-studio/plugins/obs-alpha-packer.plugin"
PLUGIN_NAME="OBS Alpha Packer"

echo "=================================="
echo " $PLUGIN_NAME Uninstaller"
echo " $PLUGIN_NAME アンインストーラー"
echo "=================================="
echo ""

# Check if plugin is installed
if [ ! -d "$PLUGIN_PATH" ]; then
    echo "Plugin not found. It may have already been uninstalled."
    echo "插件未找到，可能已经被卸载。"
    echo "プラグインが見つかりません。既にアンインストールされている可能性があります。"
    echo ""
    echo "Press any key to exit / 按任意键退出 / 任意のキーを押して終了..."
    read -n 1
    exit 0
fi

# Check if OBS is running
if pgrep -x "OBS" > /dev/null 2>&1 || pgrep -x "obs" > /dev/null 2>&1; then
    echo "WARNING: OBS Studio is currently running."
    echo "Please quit OBS Studio before uninstalling."
    echo ""
    echo "警告：OBS Studio 正在运行中。"
    echo "请先退出 OBS Studio 再卸载。"
    echo ""
    echo "警告：OBS Studio が実行中です。"
    echo "アンインストール前に OBS Studio を終了してください。"
    echo ""

    # Ask user to quit OBS (English / Chinese / Japanese)
    osascript -e 'display dialog "OBS Studio is running.\nQuit OBS Studio to continue?\n\nOBS Studio 正在运行中。\n是否退出 OBS Studio 继续卸载？\n\nOBS Studio が実行中です。\n終了して続行しますか？" buttons {"Quit / 退出 / 終了", "Cancel / 取消 / キャンセル"} default button 1 with icon caution with title "OBS Alpha Packer Uninstaller"' 2>/dev/null

    if [ $? -eq 0 ]; then
        osascript -e 'tell application "OBS" to quit' 2>/dev/null
        sleep 2

        if pgrep -x "OBS" > /dev/null 2>&1 || pgrep -x "obs" > /dev/null 2>&1; then
            killall "OBS" 2>/dev/null || killall "obs" 2>/dev/null
            sleep 1
        fi
    else
        echo "Uninstall cancelled. / 卸载已取消。 / アンインストールがキャンセルされました。"
        exit 1
    fi
fi

# Confirm uninstall (English / Chinese / Japanese)
osascript -e 'display dialog "Are you sure you want to uninstall OBS Alpha Packer?\n\n确定要卸载 OBS Alpha Packer 吗？\n\nOBS Alpha Packer をアンインストールしますか？" buttons {"Uninstall / 卸载 / 削除", "Cancel / 取消 / キャンセル"} default button 2 with icon caution with title "OBS Alpha Packer Uninstaller"' 2>/dev/null

if [ $? -ne 0 ]; then
    echo "Uninstall cancelled. / 卸载已取消。 / アンインストールがキャンセルされました。"
    exit 0
fi

# Remove plugin
echo "Removing plugin... / 正在删除插件... / プラグインを削除中..."
rm -rf "$PLUGIN_PATH"

# Check if removal was successful
if [ -d "$PLUGIN_PATH" ]; then
    echo ""
    echo "ERROR: Failed to remove plugin."
    echo "错误：删除插件失败。"
    echo "エラー：プラグインの削除に失敗しました。"
    osascript -e 'display dialog "Failed to remove plugin.\n\n删除插件失败。\n\nプラグインの削除に失敗しました。" buttons {"OK"} default button 1 with icon stop with title "OBS Alpha Packer Uninstaller"' 2>/dev/null
    exit 1
fi

echo ""
echo "=================================="
echo " Uninstall Complete!"
echo " 卸载完成！"
echo " アンインストール完了！"
echo "=================================="
echo ""
echo "Plugin removed from / 已删除插件 / 削除されたプラグイン:"
echo "  $PLUGIN_PATH"
echo ""

osascript -e 'display dialog "OBS Alpha Packer has been uninstalled successfully.\n\nOBS Alpha Packer 已成功卸载。\n\nOBS Alpha Packer が正常にアンインストールされました。" buttons {"OK"} default button 1 with icon note with title "OBS Alpha Packer Uninstaller"' 2>/dev/null

echo "Press any key to exit / 按任意键退出 / 任意のキーを押して終了..."
read -n 1
