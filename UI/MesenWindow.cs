using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.Primitives;
using Avalonia.Media;
using Avalonia.Platform;
using Avalonia.VisualTree;
using Mesen.Config;
using System;

namespace Mesen;

public class MesenWindow : Window
{
	//Windows takes the icon out of the program, Linux has to be given one for the title bar and the task bar
	private static readonly Lazy<WindowIcon> _linuxIcon = new(() => new WindowIcon(AssetLoader.Open(new Uri("avares://Mesen/Assets/MesenIcon.png"))));

	static MesenWindow()
	{
		PopupRoot.ClientSizeProperty.Changed.AddClassHandler<PopupRoot>((s, e) => {
			foreach(var v in s.GetVisualChildren()) {
				SetTextRenderingMode(v);
			}
		});
	}

	protected override void OnInitialized()
	{
		base.OnInitialized();
		Focusable = true;
		if(OperatingSystem.IsLinux()) {
			Icon = _linuxIcon.Value;
		}
		SetTextRenderingMode(this);
	}

	private static void SetTextRenderingMode(Visual v)
	{
		switch(ConfigManager.Config.Preferences.FontAntialiasing) {
			case FontAntialiasing.Disabled:
				TextOptions.SetTextRenderingMode(v, TextRenderingMode.Alias);
				break;

			case FontAntialiasing.Antialias:
				TextOptions.SetTextRenderingMode(v, TextRenderingMode.Antialias);
				break;

			default:
			case FontAntialiasing.SubPixelAntialias:
				TextOptions.SetTextRenderingMode(v, TextRenderingMode.SubpixelAntialias);
				break;
		}
	}

	protected override void OnClosed(EventArgs e)
	{
		base.OnClosed(e);

		if(DataContext is IDisposable disposable) {
			disposable.Dispose();
		}

		//This fixes (or just dramatically reduces?) a memory leak
		//Most windows don't get GCed properly if this isn't done, leading to large memory leaks
		DataContext = null;
	}
}
