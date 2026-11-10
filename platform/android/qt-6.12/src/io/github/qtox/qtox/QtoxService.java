// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

package io.github.qtox.qtox;

import android.Manifest;
import android.app.Activity;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ServiceInfo;
import android.graphics.BitmapFactory;
import android.graphics.drawable.Icon;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import org.qtproject.qt.android.bindings.QtService;

/**
 * Run qTox main() with --service in a separate process so Tox stays connected when the
 * UI closes.
 */
public class QtoxService extends QtService
{
    private static final String SERVICE_CHANNEL_ID = "service";
    private static final String MESSAGES_CHANNEL_ID = "messages";
    // The ongoing notification, KeepAliveService's too.
    static final int SERVICE_NOTIFICATION_ID = 1;
    // The other notifications have a tag each, and this ID.
    private static final int TAGGED_NOTIFICATION_ID = 0;

    // Active service instance created by Android.
    private static QtoxService instance;
    // Ongoing notification status text.
    private static String status;

    /** Whether the service runs in this process. */
    static boolean runsHere()
    {
        return instance != null;
    }

    /** Start the service from UI main(). */
    public static void start(Activity activity)
    {
        startInForeground(activity, QtoxService.class);
    }

    /** Start a foreground service with an ongoing notification. */
    static void startInForeground(Activity activity, Class<?> service)
    {
        Intent intent = new Intent(activity, service);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            activity.startForegroundService(intent);
        } else {
            activity.startService(intent);
        }

        // Android 13+ requires POST_NOTIFICATIONS to show the service
        // notification.
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU
            && activity.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS)
                   != PackageManager.PERMISSION_GRANTED) {
            activity.runOnUiThread(
                () -> activity.requestPermissions(new String[] {Manifest.permission.POST_NOTIFICATIONS}, 0));
        }
    }

    // Notification action constants matching INotifier::Actions.
    private static final int REPLY = 1;
    private static final int ANSWER_OR_DECLINE = 2;
    // Page name for answering calls (QmlApp answerRequest).
    private static final String ANSWER = "answer";

    /**
     * Show or replace the notification for the given tag (called from service main()). The
     * actions parameter selects extra notification buttons.
     */
    public static void showNotification(Context context, String tag, String title, String text,
                                        byte[] icon, int actions)
    {
        Notification.Builder builder =
            newBuilder(context, MESSAGES_CHANNEL_ID, R.string.messages_channel,
                       NotificationManager.IMPORTANCE_HIGH)
                .setSmallIcon(R.drawable.qtox_logo)
                .setContentTitle(title)
                .setContentText(text)
                .setStyle(new Notification.BigTextStyle().bigText(text))
                .setCategory(Notification.CATEGORY_MESSAGE)
                .setAutoCancel(true)
                .setContentIntent(PendingIntent.getActivity(context, 0, QtoxActivity.open(context, tag),
                                                            PendingIntent.FLAG_IMMUTABLE));
        if (icon.length > 0) {
            builder.setLargeIcon(BitmapFactory.decodeByteArray(icon, 0, icon.length));
        }
        if (actions == REPLY) {
            builder.addAction(NotificationReceiver.reply(context, tag));
        } else if (actions == ANSWER_OR_DECLINE) {
            builder.setCategory(Notification.CATEGORY_CALL)
                .setAutoCancel(false)
                .setOngoing(true)
                .addAction(NotificationReceiver.decline(context, tag))
                .addAction(new Notification.Action
                               .Builder(Icon.createWithResource(context, R.drawable.qtox_logo),
                                        context.getString(R.string.answer),
                                        PendingIntent.getActivity(context, 1,
                                                                  QtoxActivity.open(context, ANSWER),
                                                                  PendingIntent.FLAG_IMMUTABLE))
                               .build());
        }
        context.getSystemService(NotificationManager.class)
            .notify(tag, TAGGED_NOTIFICATION_ID, builder.build());
    }

    /** Cancel a notification from service main(). */
    public static void cancelNotification(Context context, String tag)
    {
        context.getSystemService(NotificationManager.class).cancel(tag, TAGGED_NOTIFICATION_ID);
    }

    @Override public void onCreate()
    {
        instance = this;
        status = getString(R.string.service_starting);
        // Enter foreground immediately because Android stops services from
        // startForegroundService() before Qt finishes starting.
        goForeground(false, false);
        super.onCreate();
    }

    @Override public void onDestroy()
    {
        instance = null;
        super.onDestroy();
    }

    private void goForeground(boolean microphone, boolean camera)
    {
        Notification notification = statusNotification(this, status);
        int recording = 0;
        if (microphone) {
            recording |= ServiceInfo.FOREGROUND_SERVICE_TYPE_MICROPHONE;
        }
        if (camera) {
            recording |= ServiceInfo.FOREGROUND_SERVICE_TYPE_CAMERA;
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.UPSIDE_DOWN_CAKE) {
            startForeground(SERVICE_NOTIFICATION_ID, notification,
                            ServiceInfo.FOREGROUND_SERVICE_TYPE_REMOTE_MESSAGING | recording);
        } else if (recording != 0 && Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            startForeground(SERVICE_NOTIFICATION_ID, notification, recording);
        } else {
            startForeground(SERVICE_NOTIFICATION_ID, notification);
        }
    }

    /**
     * Update foreground recording flags from service main(). Android 11+ requires declaring
     * active audio or video capture before opening the microphone or camera.
     */
    public static void setRecording(boolean microphone, boolean camera)
    {
        QtoxService service = instance;
        if (service == null) {
            return;
        }
        Runnable apply = () -> {
            try {
                service.goForeground(microphone, camera);
                return;
            } catch (SecurityException e) {
                // Missing permission or background launch prevents sending audio and video.
                Log.w("qTox", "Can't record: " + e.getMessage());
            }
            if (camera) {
                try {
                    // Retry with microphone only.
                    service.goForeground(microphone, false);
                } catch (SecurityException e) {
                    Log.w("qTox", "Can't record audio: " + e.getMessage());
                }
            }
        };
        if (Looper.myLooper() == Looper.getMainLooper()) {
            apply.run();
            return;
        }
        CountDownLatch done = new CountDownLatch(1);
        service.runOnMain(() -> {
            try {
                apply.run();
            } finally {
                done.countDown();
            }
        });
        try {
            done.await(2, TimeUnit.SECONDS);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }

    private void runOnMain(Runnable action)
    {
        new Handler(Looper.getMainLooper()).post(action);
    }

    /** Update the ongoing notification text from service main(). */
    public static void showStatus(Context context, String newStatus)
    {
        status = newStatus;
        context.getSystemService(NotificationManager.class)
            .notify(SERVICE_NOTIFICATION_ID, statusNotification(context, newStatus));
    }

    /** Build the current ongoing notification. */
    static Notification statusNotification(Context context)
    {
        if (status == null) {
            return statusNotification(context, context.getString(R.string.service_starting));
        }
        return statusNotification(context, status);
    }

    private static Notification statusNotification(Context context, String status)
    {
        return newBuilder(context, SERVICE_CHANNEL_ID, R.string.service_channel,
                          NotificationManager.IMPORTANCE_LOW)
            .setSmallIcon(R.drawable.qtox_logo)
            .setContentTitle(context.getApplicationInfo().loadLabel(context.getPackageManager()))
            .setContentText(status)
            .setContentIntent(PendingIntent.getActivity(context, 0,
                                                        new Intent(context, QtoxActivity.class),
                                                        PendingIntent.FLAG_IMMUTABLE))
            .setOngoing(true)
            // Android otherwise bundles it with the messages.
            .setGroup(SERVICE_CHANNEL_ID)
            .build();
    }

    private static Notification.Builder newBuilder(Context context, String channelId,
                                                   int channelName, int importance)
    {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            context.getSystemService(NotificationManager.class)
                .createNotificationChannel(
                    new NotificationChannel(channelId, context.getString(channelName), importance));
            return new Notification.Builder(context, channelId);
        }
        return new Notification.Builder(context);
    }
}
