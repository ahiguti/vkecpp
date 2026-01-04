package com.example.vulkantest;

import org.libsdl.app.SDLActivity;
public class VulkanTestActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[]{ "SDL3", "vulkantest" };
    }
}
